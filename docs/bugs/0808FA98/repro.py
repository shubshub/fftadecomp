#!/usr/bin/env python3
"""Behavioural case for func_0808FA98: the "no unit" fallback tests the wrong pointer.

    python3 docs/bugs/0808FA98/repro.py [path/to/baserom.bin]

Runs phase 0 of the battle-notice banner from the ORIGINAL function bytes of
your ROM and from the -DBUGFIX build of src/**/0808FA98.c under a Thumb
emulator, from the same memory states.  The unit to centre the camera on comes
from the ROM's own func_0809966C, run unchanged on a unit list.  With an empty
list it returns NULL: the ROM then reads the unit's x, y (the height) and z from
0x00000008, 0x0000000A and 0x0000000C (the BIOS page, open bus) and pans the
camera there, while the BUGFIX build takes the fallback the ROM can never
take and centres on the notice owner's tile.  With units in the list (two
non-trigger states) both builds pan to the same unit.  Exits 0 when every
assertion holds.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

The BIOS page 0x00000000-0x00003FFF is modelled as the hardware has it for
code running from ROM: every read returns the last BIOS opcode fetched
(GBATEK, "GBA Unpredictable Things").  The case runs the trigger with the two
words a game sees most: 0xE3A02004 after a SWI returns (the word
docs/bugs/0809D128 uses) and 0xE55EC002 after an IRQ returns.  Reads there
are logged.

ROM code that runs unchanged: func_08096D7C (returns *data_0200F4B0, the
battle), func_0809966C and everything it calls (func_08099D34, the list walk
func_080C7CC0, func_0809ABE8, func_080C7B74, func_0809AC20, func_080C82B8,
_call_via_r2).

Stubs (each entry is replaced by `bx lr` plus a Python behaviour):
  * func_08022840 (heap allocator): bump blocks; func_08022854 (free): logged.
  * g_callbacks_0836D4B8[0] (IWRAM 0x03005E78): zero-fills (dst, size).
  * func_080920DC returns a context address; func_08092084 is counted.
  * func_0801CC18 (map height at a tile) returns HEIGHT and logs its tile.
  * func_08096F3C (start a camera pan to x, y, z; y is the height) logs its three s16
    arguments: that call is what the case compares.
  * The callees of later phases (func_08096F7C, func_0809209C, func_08141520,
    func_080920BC, func_08000D90, func_08092210, func_08001F34) are logged;
    phase 0 reaches none of them.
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

ADDRESS, EXTENT = 0x0808FA98, 1808
BIOS, BIOS_SIZE = 0x00000000, 0x4000
OPEN_BUS_WORDS = (0xE3A02004, 0xE55EC002)
FILL = 0x03005E78                          # g_callbacks_0836D4B8[0]
ALLOC, FREE = 0x08022840, 0x08022854
DIVSI3 = 0x081426B8
BATTLE_POINTER = 0x0200F4B0                # data_0200F4B0, read by func_08096D7C
STATE = EWRAM + 0x6000                     # OverlayState
STATE_SIZE = 0x328
OWNER, POSITION = EWRAM + 0x7000, EWRAM + 0x7100
BATTLE, LIST = EWRAM + 0x8000, EWRAM + 0x8100
NODES, UNITS, ACTORS = EWRAM + 0x8200, EWRAM + 0x8400, EWRAM + 0x8800
CONTEXT, RESOURCE = EWRAM + 0x9000, EWRAM + 0x9800
HEAP = EWRAM + 0x20000
OWNER_TILE, HEIGHT = (5, 7), 3
LATER = ("func_08096F7C", "func_0809209C", "func_08141520", "func_080920BC",
         "func_08000D90", "func_08092210", "func_08001F34")
_config_symbols = data_symbols


def data_symbols():
    """The harness's symbol table plus the division runtime, whose name carries no address."""
    return {**_config_symbols(), "__divsi3": DIVSI3}


def s16(value):
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def behaviours():
    def context(m):
        m.log.append(("func_080920DC", m.reg(0)))
        m.set_reg(0, CONTEXT)

    def lines(m):
        m.lines += 1

    def height(m):
        m.log.append(("func_0801CC18", m.reg(0) & 0xFF, m.reg(1) & 0xFF))
        m.set_reg(0, HEIGHT)

    def pan(m):
        m.pans.append((s16(m.reg(0)), s16(m.reg(1)), s16(m.reg(2))))

    def later(name):
        return lambda m: m.log.append((name,))
    table = {"func_080920DC": context, "func_08092084": lines,
             "func_0801CC18": height, "func_08096F3C": pan}
    table.update({name: later(name) for name in LATER})
    return table


def prepare(m):
    m.heap, m.log, m.lines, m.pans, m.bios = HEAP, [], 0, [], []
    m.uc.mem_map(BIOS, BIOS_SIZE)
    m.uc.hook_add(UC_HOOK_MEM_READ, lambda uc, access, address, size, value, _:
                  m.bios.append((hex(address), size)), begin=BIOS, end=BIOS + BIOS_SIZE - 1)

    def alloc(m):
        size = m.reg(0)
        block = m.heap
        m.heap = (block + size + 3) & ~3
        m.set_reg(0, block)

    m.stub(ALLOC, alloc)
    m.stub(FREE, lambda m: m.log.append(("free", hex(m.reg(0)))))
    m.stub(FILL, lambda m: m.uc.mem_write(m.reg(0), bytes(m.reg(1))))


def machines(rom, fixed_obj):
    original = Machine(rom)
    prepare(original)
    for name, behaviour in behaviours().items():
        original.stub(address_of(name, {}), behaviour)
    fixed = Machine(rom)
    prepare(fixed)
    entry = install_fixed(fixed, fixed_obj, {
        **behaviours(), "func_08022854": FREE, "func_08096D7C": 0x08096D7C,
        "func_0809966C": 0x0809966C, "__divsi3": DIVSI3})
    return (original, ADDRESS), (fixed, entry)


def setup(m, units, open_bus):
    """The banner's state in phase 0, its owner, and the battle's unit list.
    units: (x, y, z, flagged) per unit, y the height; flagged sets actor flag 0x4000,
    the flag func_0809966C prefers (func_080C82B8)."""
    m.log, m.lines, m.pans, m.bios = [], 0, [], []
    m.uc.mem_write(BIOS, struct.pack("<I", open_bus) * (BIOS_SIZE // 4))
    m.uc.mem_write(STATE, bytes(STATE_SIZE))
    m.w32(STATE + 0x290, RESOURCE)             # resource, freed by phase 0
    m.w32(STATE + 0x2CC, OWNER)                # owner
    m.uc.mem_write(OWNER, bytes(8))
    m.w32(OWNER + 4, POSITION)
    m.uc.mem_write(POSITION, bytes([0, 0, 0, 0, 0, *OWNER_TILE, 0]))
    m.w32(BATTLE_POINTER, BATTLE)
    m.uc.mem_write(BATTLE, bytes(0x20))
    m.w32(BATTLE + 0x18, LIST)                 # the battle's unit list
    m.uc.mem_write(LIST, bytes(8))
    previous = 0
    for k, (x, y, z, flagged) in enumerate(units):
        node, unit, actor = NODES + 12 * k, UNITS + 16 * k, ACTORS + 0x40 * k
        m.uc.mem_write(actor, bytes(0x40))
        m.w16(actor + 0x28, 0x4000 if flagged else 0)
        m.uc.mem_write(unit, bytes(16))
        m.w32(unit, actor)
        m.w16(unit + 8, x)
        m.w16(unit + 10, y)
        m.w16(unit + 12, z)
        m.uc.mem_write(node, struct.pack("<III", unit, previous, 0))
        if previous:
            m.w32(previous + 8, node)
        else:
            m.w32(LIST + 4, node)
        previous = node


def phase0(m, entry):
    result = m.call(entry, STATE, 0, 0) & 0xFF
    return {"returns": result, "pans": m.pans, "BIOS reads": m.bios,
            "height lookups": [e for e in m.log if e[0] == "func_0801CC18"],
            "later phases": [e for e in m.log if e[0] in LATER]}


def snapshot(m):
    return bytes(m.uc.mem_read(STATE, STATE_SIZE))


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
          f"[{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    c = Checks()
    c.check("ROM 0x0808FD64: adds r2, r0, #0 (unit = func_0809966C's result); "
            "0x0808FD66: cmp r6, #0 (r6 = state)", rom[0x8FD64:0x8FD68].hex(), "021c002e")
    (original, rom_entry), (fixed, fixed_entry) = machines(rom, fixed_obj)
    owner_x, owner_z = OWNER_TILE
    fallback = (owner_x * 32 + 16, HEIGHT << 4, owner_z * 32 + 16)

    for n, open_bus in enumerate(OPEN_BUS_WORDS, 1):
        print(f"\n{n}. Trigger: the battle's unit list is empty, so func_0809966C returns NULL"
              f" (open bus {open_bus:#010x}).")
        for m in (original, fixed):
            setup(m, [], open_bus)
        rom_result = phase0(original, rom_entry)
        fixed_result = phase0(fixed, fixed_entry)
        print(f"   ROM    {rom_result}")
        print(f"   BUGFIX {fixed_result}")
        halves = [s16(open_bus), s16(open_bus >> 16)]
        c.check("ROM    reads unit->x, ->y, ->z through NULL (0x8, 0xA, 0xC)",
                rom_result["BIOS reads"], [("0x8", 2), ("0xa", 2), ("0xc", 2)])
        c.check("ROM    pans the camera to the open-bus halves",
                rom_result["pans"], [(halves[0], halves[1], halves[0])])
        c.check("ROM    never consults the owner's tile (the fallback is dead)",
                rom_result["height lookups"], [])
        c.check("BUGFIX no BIOS reads", fixed_result["BIOS reads"], [])
        c.check(f"BUGFIX looks up the height of the owner's tile {OWNER_TILE}",
                fixed_result["height lookups"], [("func_0801CC18", owner_x, owner_z)])
        c.check(f"BUGFIX pans to the owner's tile centre (x*32+16, height<<4, z*32+16)",
                fixed_result["pans"], [fallback])
        c.check("both return 1 and reach no later phase",
                (rom_result["returns"], fixed_result["returns"],
                 rom_result["later phases"], fixed_result["later phases"]), (1, 1, [], []))
        c.check("banner state identical in both (phase 1 next, 160 lines reset)",
                (snapshot(original) == snapshot(fixed), original.u16(STATE + 0x2E0),
                 original.lines, fixed.lines), (True, 1, 160, 160))

    cases = [("3. Non-trigger: two units, the second has actor flag 0x4000 (func_0809966C picks it)",
              [(100, 8, 200, False), (300, 24, 400, True)], (300, 24, 400)),
             ("4. Non-trigger: one unit without the flag (func_0809966C falls back to the first)",
              [(100, 8, 200, False)], (100, 8, 200))]
    for title, units, target in cases:
        print(f"\n{title}.")
        for m in (original, fixed):
            setup(m, units, OPEN_BUS_WORDS[0])
        rom_result = phase0(original, rom_entry)
        fixed_result = phase0(fixed, fixed_entry)
        print(f"   ROM    {rom_result}")
        c.check("ROM and BUGFIX: the same calls and results", rom_result, fixed_result)
        c.check(f"both pan to the unit at {target}, with no BIOS reads",
                (rom_result["pans"], rom_result["BIOS reads"]), ([target], []))
        c.check("banner state identical in both", snapshot(original) == snapshot(fixed), True)
    c.finish()


if __name__ == "__main__":
    main()
