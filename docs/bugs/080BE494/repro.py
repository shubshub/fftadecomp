#!/usr/bin/env python3
"""Behavioural case for func_080BE494: a unit without an entry for the action counts as hit.

    python3 docs/bugs/080BE494/repro.py [path/to/baserom.bin]

The same bug as in docs/bugs/080BE5F4, in the function that rates a cone or a line
instead of a spot.  A KO'd ally's list has a revival (action 5) but no entry for an
attack (here action 0x6E, a fan of four tiles).  When that ally lies in the fan, the
ROM finds no entry and reads one through NULL.

The case builds real units and their lists with the ROM's own code, then runs
func_080BE494 from the ORIGINAL bytes of your ROM and from the -DBUGFIX build of
src/**/080BE494.c under a Thumb emulator.  Exits 0 when every assertion holds.

  1. Trigger: a living enemy and a KO'd ally in the fan.  The ROM counts 2 units
     hit, the BUGFIX build 1.
  2. Non-trigger, the ally is alive: both builds return -1, the attack would hurt it.
  3. Non-trigger, the ally lies outside the fan: both builds count 1.
  4. Trigger: a KO'd enemy instead of the ally.  The ROM counts 2, the BUGFIX build 1.
  5. Non-trigger: a second living enemy whose entry has the value 0 (written by
     hand).  Both builds leave it out.
  6. Trigger: a second living enemy whose entry is missing (removed by hand).  Here
     the ROM's result depends on the BIOS word: 2 or -1.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

ROM code and data that run unchanged: the starting party's records and
func_080C9644 (creates a unit), func_080C26EC and func_080C2314 (which actions
do something to a unit), func_080B4A1C (the action's area), func_080BDECC (its
value) and everything they call.

Stubs: only the two memory routines the game keeps in IWRAM, clear
(g_callbacks_0836D4B8[0]) and copy (data_0836D4BC[0]).
The map is a flat 16 by 16 field of height 2, and the battle's unit lists, which
one callee looks through, are empty.

The BIOS page 0x00000000-0x00003FFF is modelled as the hardware has it for code
running from ROM: every read returns the last BIOS opcode fetched (GBATEK, "GBA
Unpredictable Things"), 0xE3A02004 after a SWI or 0xE55EC002 after an IRQ.  Reads
there are logged.
"""
# ---------------------------------------------------------------------------
# Harness: ROM loading, the agbcc build of the source, a minimal ELF linker
# and a Thumb machine (unicorn).  Identical in every docs/bugs/*/repro.py.
# ---------------------------------------------------------------------------
import json, os, re, shutil, struct, subprocess, sys, tempfile
from pathlib import Path

try:
    from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
    from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                                   UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR,
                                   UC_ARM_REG_PC)
except ImportError:
    sys.exit("repro.py needs unicorn: pip install unicorn (tested with 2.1.4)")

ROOT = Path(os.environ.get("FFTA_ROOT", Path(__file__).resolve().parents[3]))
ROM_BASE, ROM_SIZE = 0x08000000, 0x01000000
EWRAM, IWRAM = 0x02000000, 0x03000000
SCRATCH = 0x0A000000          # BUGFIX code and its callee stubs (not GBA memory)
RETURN = SCRATCH + 0xF000     # return address that ends a call
STACK_TOP = IWRAM + 0x7F00    # the GBA user stack top
REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)


def load_rom():
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "baserom.bin"
    data = path.read_bytes()
    if len(data) != ROM_SIZE or data[0xAC:0xB0] != b"AFXE":
        sys.exit(f"{path}: not the FFTA (AFXE) ROM")
    return data


def find_source(address):
    hits = sorted((ROOT / "src").rglob(f"{address:08X}.c"))
    if len(hits) != 1:
        sys.exit(f"expected one src/**/{address:08X}.c under {ROOT}, found {len(hits)}")
    return hits[0]


def compile_source(source, defines=()):
    """cpp -> agbcc -> as, as tools/match.py runs them; returns the .o bytes."""
    agbcc = os.path.expandvars(os.environ.get("AGBCC", "$HOME/agbcc/gcc/agbcc"))
    cpp = os.environ.get("CPP", "cpp")
    gas = os.environ.get("AS", "arm-none-eabi-as")
    for tool in (agbcc, cpp, gas):
        if shutil.which(tool) is None:
            sys.exit(f"toolchain: {tool} not found (set AGBCC / CPP / AS)")
    with tempfile.TemporaryDirectory() as tmp:
        i, s, o = (os.path.join(tmp, "f." + x) for x in "iso")
        run = lambda *cmd: subprocess.run(cmd, check=True, cwd=ROOT, env=dict(os.environ, TMPDIR=tmp))
        run(cpp, "-nostdinc", "-undef", "-I", str(ROOT / "include"),
            *("-D" + d for d in defines), str(source), "-o", i)
        run(agbcc, "-mthumb-interwork", "-O2", i, "-o", s)
        run(gas, "-mthumb-interwork", s, "-o", o)
        return Path(o).read_bytes()


def parse_elf(data):
    """.text, its relocations and the defined function symbols of an ELF32 .o."""
    shoff, = struct.unpack_from("<I", data, 0x20)
    shnum, shstrndx = struct.unpack_from("<HH", data, 0x30)
    sections = [struct.unpack_from("<10I", data, shoff + 40 * k) for k in range(shnum)]
    def string(table, offset):
        start = sections[table][4] + offset
        return data[start:data.index(b"\0", start)].decode()
    names = [string(shstrndx, sec[0]) for sec in sections]
    text_index = names.index(".text")
    text = data[sections[text_index][4]:][:sections[text_index][5]]
    symbols = []
    for sec in sections:
        if sec[1] == 2:                                   # SHT_SYMTAB
            for k in range(sec[5] // 16):
                name, value, size, info, _, shndx = struct.unpack_from("<IIIBBH", data, sec[4] + 16 * k)
                symbols.append((string(sec[6], name), value, size, info & 15, shndx))
    relocs = []
    for sec in sections:
        if sec[1] == 9 and sec[7] == text_index:          # SHT_REL for .text
            for k in range(sec[5] // 8):
                offset, info = struct.unpack_from("<II", data, sec[4] + 8 * k)
                name, _, _, kind, shndx = symbols[info >> 8]
                relocs.append((offset, info & 0xFF, name, kind == 3 and shndx == text_index))
    functions = {name: (value & ~1, size) for name, value, size, kind, shndx in symbols
                 if kind == 2 and shndx == text_index}
    return text, relocs, functions


def data_symbols():
    path = ROOT / "config" / "data_symbols.json"
    return {k: int(v, 0) for k, v in json.loads(path.read_text()).items()} if path.exists() else {}


def address_of(name, table):
    if name in table:
        return table[name]
    match = re.search(r"_([0-9A-Fa-f]{8})$", name)
    if not match:
        sys.exit(f"cannot place symbol {name}")
    return int(match.group(1), 16)


def link(obj, base, resolve):
    """Places .text at base and applies R_ARM_ABS32 / R_ARM_THM_CALL."""
    text, relocs, functions = obj
    code = bytearray(text)
    for offset, kind, name, local in relocs:
        target = base if local else resolve(name)
        if kind == 2:                                      # R_ARM_ABS32
            addend, = struct.unpack_from("<I", code, offset)
            if name.startswith("func_") and not local:
                target |= 1
            struct.pack_into("<I", code, offset, (target + addend) & 0xFFFFFFFF)
        elif kind == 10:                                   # R_ARM_THM_CALL
            high, low = struct.unpack_from("<HH", code, offset)
            addend = ((high & 0x7FF) << 12) | ((low & 0x7FF) << 1)
            addend -= (addend & 0x400000) << 1
            value = (target & ~1) + addend - (base + offset)
            if not -0x400000 <= value < 0x400000:
                sys.exit(f"BL to {name} out of range")
            struct.pack_into("<HH", code, offset, 0xF000 | ((value >> 12) & 0x7FF),
                             0xF800 | ((value >> 1) & 0x7FF))
        else:
            sys.exit(f"unsupported relocation type {kind} against {name}")
    return bytes(code), functions


class Machine:
    """A Thumb CPU with the ROM, EWRAM, IWRAM and a scratch page mapped."""

    def __init__(self, rom):
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        for base, size in ((EWRAM, 0x40000), (IWRAM, 0x8000), (ROM_BASE, ROM_SIZE), (SCRATCH, 0x10000)):
            self.uc.mem_map(base, size)
        self.uc.mem_write(ROM_BASE, rom)
        self.uc.mem_write(RETURN, b"\x70\x47")            # never executed: the run stops here
        self.stubs = {}
        self.next_stub = SCRATCH + 0xE000
        self.uc.hook_add(UC_HOOK_CODE, self._stub_hook, begin=SCRATCH + 0xE000, end=SCRATCH + 0xEFFF)

    def _stub_hook(self, uc, address, size, _):
        if address in self.stubs:
            self.stubs[address](self)

    def stub(self, address, behaviour):
        """Replaces the callee at address with `bx lr` after running behaviour(machine)."""
        self.uc.mem_write(address & ~1, b"\x70\x47")
        self.stubs[address & ~1] = behaviour
        self.uc.hook_add(UC_HOOK_CODE, self._stub_hook, begin=address & ~1, end=address & ~1)

    def scratch_stub(self, behaviour):
        address = self.next_stub
        self.next_stub += 4
        self.uc.mem_write(address, b"\x70\x47")
        self.stubs[address] = behaviour
        return address

    def veneer(self, target):
        address = self.next_stub = (self.next_stub + 3) & ~3
        self.next_stub += 16
        self.uc.mem_write(address, struct.pack("<6HI", 0xB401, 0x4802, 0x4684, 0xBC01,
                                               0x4760, 0x46C0, target | 1))
        return address

    def load(self, address, code):
        self.uc.mem_write(address, code)

    def reg(self, index):
        return self.uc.reg_read(REGS[index])

    def set_reg(self, index, value):
        self.uc.reg_write(REGS[index], value & 0xFFFFFFFF)

    def stack_arg(self, n):
        """The n-th stacked argument (0 = the fifth) at a callee's entry."""
        return self.u32(self.uc.reg_read(UC_ARM_REG_SP) + 4 * n)

    def call(self, address, *args):
        sp = STACK_TOP - 0x40
        for k, value in enumerate(args[4:]):
            self.w32(sp + 4 * k, value)
        for k, value in enumerate(args[:4]):
            self.set_reg(k, value)
        self.uc.reg_write(UC_ARM_REG_SP, sp)
        self.uc.reg_write(UC_ARM_REG_LR, RETURN | 1)
        self.uc.emu_start(address | 1, RETURN, count=2_000_000)
        if self.uc.reg_read(UC_ARM_REG_PC) & ~1 != RETURN:
            sys.exit(f"call to {address:08X} did not return")
        return self.reg(0)

    def u8(self, a):  return self.uc.mem_read(a, 1)[0]
    def u16(self, a): return struct.unpack("<H", self.uc.mem_read(a, 2))[0]
    def s16(self, a): return struct.unpack("<h", self.uc.mem_read(a, 2))[0]
    def u32(self, a): return struct.unpack("<I", self.uc.mem_read(a, 4))[0]
    def s32(self, a): return struct.unpack("<i", self.uc.mem_read(a, 4))[0]
    def w8(self, a, v):  self.uc.mem_write(a, struct.pack("<B", v & 0xFF))
    def w16(self, a, v): self.uc.mem_write(a, struct.pack("<H", v & 0xFFFF))
    def w32(self, a, v): self.uc.mem_write(a, struct.pack("<I", v & 0xFFFFFFFF))


def build_pair(rom, address, extent):
    """Compiles the source twice.  The default build, linked at the function's
    own address, must equal the ROM bytes: that checks the ROM, the toolchain
    and this linker at once.  Returns the source path and the -DBUGFIX object."""
    source = find_source(address)
    table = data_symbols()
    default, functions = link(parse_elf(compile_source(source)), address,
                              lambda n: address_of(n, table))
    start, size = functions.get(f"func_{address:08X}", (0, 0))
    if size != extent or default[start:start + size] != rom[address - ROM_BASE:][:extent]:
        sys.exit(f"default build of {source} does not reproduce the ROM bytes")
    return source, parse_elf(compile_source(source, ["BUGFIX"]))


def install_fixed(machine, obj, bindings):
    """Links the -DBUGFIX object into the scratch page; returns its entry.

    The scratch page is out of BL range of the ROM, so each call goes to a
    slot there: bindings[name] is either a Python stub (the same behaviour
    the ROM callee is given) or a ROM address, reached through a veneer that
    keeps r0-r3 and lr (ldr r0, =target; mov ip, r0; bx ip)."""
    table = data_symbols()
    slots = {}
    for name, binding in bindings.items():
        if callable(binding):
            slots[name] = machine.scratch_stub(binding)
        else:
            slots[name] = machine.veneer(binding)
    def resolve(name):
        if name in slots:
            return slots[name]
        if name.startswith("func_"):
            sys.exit(f"the BUGFIX build calls {name}, which this case does not bind")
        return address_of(name, table)
    code, functions = link(obj, SCRATCH, resolve)
    machine.load(SCRATCH, code)
    (start, _), = functions.values()
    return SCRATCH + start


class Checks:
    def __init__(self):
        self.failed = 0

    def check(self, label, got, want):
        ok = got == want
        self.failed += not ok
        print(f"  [{'ok' if ok else 'FAIL'}] {label}: {got!r}" + ("" if ok else f" (expected {want!r})"))

    def finish(self):
        print("\nall assertions hold" if not self.failed else f"\n{self.failed} assertion(s) failed")
        sys.exit(1 if self.failed else 0)
# ----------------------------------------------------------------------------
from unicorn import UC_HOOK_MEM_READ

ADDRESS, EXTENT = 0x080BE494, 352
BIOS, BIOS_SIZE = 0x00000000, 0x4000
OPEN_BUS_WORDS = (0xE3A02004, 0xE55EC002)
CLEAR_POINTER, COPY_POINTER = 0x0836D4B8, 0x0836D4BC
PARTY_SOURCES = 0x0854CD54 + 40 * 28 + 4       # mission record 28: the starting party
PARTY, RECORD_SIZE = 0x02000080, 0x108         # g_state_02000080
HP, FLAGS, X_BYTE, Y_BYTE = 0x18, 0x28, 0xF6, 0xF7
BATTLE_POINTER, MAP_STATE = 0x0200F4B0, 0x02007F10
OWN_SIDE, OTHER_SIDE = EWRAM + 0x20000, EWRAM + 0x23000
ENTRY_SIZE, RESULT_SIZE, RESULT_COUNT, GROUP_COUNT = 0x328, 20, 0x324, 0x2908
CHOICES, OWNERS, SEARCH = EWRAM + 0x26000, EWRAM + 0x26100, EWRAM + 0x26200
TILES, BATTLE, HEIGHTS, REQUEST = EWRAM + 0x26800, EWRAM + 0x27000, EWRAM + 0x28000, EWRAM + 0x29000
ATTACK, REVIVE = 0x6E, 5
TOWARDS = 3                                    # the direction in which x grows
VALUE = 0xC                                    # in an entry
CASTER, ENEMY, ALLY = 0, 2, 3                  # party members; ENEMY gets the enemy flag
ENEMY_TILE = (4, 4)


def machine(rom, word):
    m = Machine(rom)
    m.uc.mem_map(BIOS, BIOS_SIZE)
    m.uc.mem_write(BIOS, struct.pack("<I", word) * (BIOS_SIZE // 4))
    m.null_reads = []
    m.uc.hook_add(UC_HOOK_MEM_READ, lambda uc, access, address, size, value, _:
                  m.null_reads.append(hex(address)), begin=BIOS, end=BIOS + BIOS_SIZE - 1)
    m.stub(m.u32(CLEAR_POINTER) & ~1, lambda m: m.uc.mem_write(m.reg(0), bytes(m.reg(1))))
    m.stub(m.u32(COPY_POINTER) & ~1, lambda m: m.uc.mem_write(
        m.reg(0), bytes(m.uc.mem_read(m.reg(1), m.reg(2)))))
    return m


def scene(m, ally_hp, ally_tile, enemy=False):
    """A caster at (3, 4), an enemy in front of it, an ally, and what each action does to them.

    With enemy set, the third unit is a second enemy instead of an ally."""
    for k in range(6):
        m.call(0x080C9644, PARTY + RECORD_SIZE * k, m.u32(PARTY_SOURCES) + 0x30 * k, 0)
        m.w32(OWNERS + 4 * k, PARTY + RECORD_SIZE * k)
    for k, (x, y) in ((CASTER, (3, 4)), (ENEMY, ENEMY_TILE), (ALLY, ally_tile)):
        m.w8(PARTY + RECORD_SIZE * k + X_BYTE, x)
        m.w8(PARTY + RECORD_SIZE * k + Y_BYTE, y)
    m.w16(PARTY + RECORD_SIZE * ENEMY + FLAGS, 0x8000)
    m.w16(PARTY + RECORD_SIZE * ALLY + HP, ally_hp)
    if enemy:
        m.w16(PARTY + RECORD_SIZE * ALLY + FLAGS, 0x8000)
    m.w32(BATTLE_POINTER, BATTLE)
    for k in range(16):
        m.w32(BATTLE + 4 * k, BATTLE + 0x80)
    m.w32(MAP_STATE + 4, HEIGHTS)
    for offset, value in ((8, 16), (0xA, 0), (0xC, 0), (0xD, 16), (0xF, 16)):
        m.w8(MAP_STATE + offset, value)            # row length, then x, y, width, depth
    m.uc.mem_write(HEIGHTS, bytes([2, 0]) * 256)
    m.w32(CHOICES, OWNERS + 4 * CASTER)
    lists = []
    groups = ((OTHER_SIDE, (ENEMY, ALLY)),) if enemy else ((OTHER_SIDE, (ENEMY,)), (OWN_SIDE, (ALLY,)))
    for group, units in groups:
        m.w16(group + GROUP_COUNT, len(units))
        for k, unit in enumerate(units):
            m.w32(group + ENTRY_SIZE * k, OWNERS + 4 * unit)
        for n, action in enumerate((ATTACK, REVIVE)):
            m.w16(CHOICES + 4 + 2 * n, action)
            m.w16(CHOICES + 0x56, n)
            index = 0
            while index != 0xFF:                   # one unit per call, as func_080C286C does
                index = m.call(0x080C26EC, group, CHOICES, 0, 0, 0, index) & 0xFF
        for k in range(len(units)):
            entry = group + ENTRY_SIZE * k
            lists.append([m.u16(entry + 4 + RESULT_SIZE * n) for n in range(m.u16(entry + RESULT_COUNT))])
    return lists


def rate(m, entry):
    """The fan of the attack, then func_080BE494 on it: (tiles, units counted, reads through NULL)."""
    m.w32(REQUEST, PARTY + RECORD_SIZE * CASTER)
    m.uc.mem_write(REQUEST + 4, bytes([3, 4, *ENEMY_TILE]))
    m.w16(REQUEST + 8, ATTACK)
    m.w16(REQUEST + 10, 0)
    count = m.call(0x080B4A1C, REQUEST, TOWARDS, 1, TILES)
    tiles = [tuple(m.uc.mem_read(TILES + 4 * n, 2)) for n in range(count)]
    m.w32(SEARCH, OWNERS + 4 * CASTER)
    m.w16(SEARCH + 8, ATTACK)
    m.w32(SEARCH + 0xC, OTHER_SIDE)                # the side the attack is meant for
    m.w32(SEARCH + 0x10, OWN_SIDE)
    m.w8(SEARCH + 0x28, 0)
    m.null_reads = []
    result = m.call(entry, SEARCH, TILES, count)
    return sorted(tiles), result - (1 << 32) if result >> 31 else result, m.null_reads


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
          f"[{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    c = Checks()
    table = data_symbols()
    names = {name for _, _, name, local in fixed_obj[1] if not local and name.startswith("func_")}

    def both(word, ally_hp, ally_tile, enemy=False, change=None):
        results = []
        for fixed in (False, True):
            m = machine(rom, word)
            lists = scene(m, ally_hp, ally_tile, enemy)
            if change:
                m.w16(OTHER_SIDE + ENTRY_SIZE + 4 + change[0], change[1])
            entry = install_fixed(m, fixed_obj, {n: address_of(n, table) for n in names}) if fixed else ADDRESS
            results.append((lists, *rate(m, entry)))
        return results

    fan = [(4, 4), (5, 3), (5, 4), (5, 5)]
    for word in OPEN_BUS_WORDS:
        print(f"\nOpen bus {word:#010x}.")
        print(" 1. Trigger: a KO'd ally at (5, 4), behind the enemy.")
        (lists, tiles, count, reads), (_, _, fixed_count, fixed_reads) = both(word, 0, (5, 4))
        c.check("the ROM's own area of the attack", tiles, fan)
        c.check("the ROM's own lists: the attack for the enemy, only the revival for the ally",
                lists, [[ATTACK], [REVIVE]])
        c.check("ROM    counts 2 units hit, reads the value (twice) and the flags through NULL",
                (count, reads), (2, ["0xc", "0xc", "0x11"]))
        c.check("BUGFIX counts 1, no such read", (fixed_count, fixed_reads), (1, []))
        for title, hp, tile, want, own in ((" 2. Non-trigger: the ally at (5, 4) is alive.", 9, (5, 4), -1, [ATTACK]),
                                           (" 3. Non-trigger: the KO'd ally lies at (8, 8).", 0, (8, 8), 1, [REVIVE])):
            print(title)
            (lists, _, count, reads), (_, _, fixed_count, fixed_reads) = both(word, hp, tile)
            c.check("the ally's list", lists[1], own)
            c.check(f"ROM    returns {want}, without such a read", (count, reads), (want, []))
            c.check("BUGFIX the same", (fixed_count, fixed_reads), (want, []))
        print(" 4. Trigger: a KO'd enemy at (5, 4).")
        (lists, _, count, reads), (_, _, fixed_count, fixed_reads) = both(word, 0, (5, 4), enemy=True)
        c.check("the lists of the two enemies", lists, [[ATTACK], [REVIVE]])
        c.check("ROM    counts 2, reads through NULL", (count, reads), (2, ["0xc", "0xc", "0x11"]))
        c.check("BUGFIX counts 1, no such read", (fixed_count, fixed_reads), (1, []))
        print(" 5. Non-trigger: a second living enemy at (5, 4), its entry has the value 0.")
        (lists, _, count, reads), (_, _, fixed_count, fixed_reads) = both(
            word, 9, (5, 4), enemy=True, change=(VALUE, 0))
        c.check("the lists of the two enemies", lists, [[ATTACK], [ATTACK]])
        c.check("ROM    counts 1, without such a read", (count, reads), (1, []))
        c.check("BUGFIX the same", (fixed_count, fixed_reads), (1, []))
        print(" 6. Trigger: a second living enemy at (5, 4), its entry is missing.")
        (_, _, count, reads), (_, _, fixed_count, fixed_reads) = both(
            word, 9, (5, 4), enemy=True, change=(0, 0x7FFF))
        want = 2 if word == 0xE3A02004 else -1
        c.check(f"ROM    returns {want}, reads through NULL", (count, reads[:2]), (want, ["0xc", "0xc"]))
        c.check("BUGFIX counts 1, no such read", (fixed_count, fixed_reads), (1, []))
    c.finish()


if __name__ == "__main__":
    main()
