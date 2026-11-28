#!/usr/bin/env python3
"""Behavioural case for func_080C2314: an absorbed Attack is scored as damage.

    python3 docs/bugs/080C2314/repro.py [path/to/baserom.bin]

Runs the ORIGINAL function bytes from your ROM and the -DBUGFIX build of
src/**/080C2314.c under a Thumb emulator, from the same memory states, for
action 0 (Attack).  When the target absorbs the weapon element for more than
its missing HP, the ROM clamps the heal to +(max HP - HP), the size of the
heal with the sign of damage, and reports kind 0x15 (damage) with a positive
total; the BUGFIX build reports kind 0x26 (healing) with the negated total.
Four non-trigger states (a smaller heal, plain damage, overkill damage, an
absorb at full HP) give identical results.  Every result is also compared
with a model of the intended rule: the effect is the HP change the attack
would really make, hp - clamp(hp - value, 0, max).  Exits 0 when every
assertion holds.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

ROM code that runs unchanged: func_080C7EA4 (the unit-record getter: selector
0x13 reads HP at record+0x18, 0x14 max HP at record+0x1A) and func_080C8280
(the KO test, HP == 0).

Stubs (each entry is replaced by `bx lr` plus a Python behaviour):
  * func_0812E0BC (hit chance): returns CHANCE.
  * func_08130200 (the predicted HP effect of the action, damage > 0, an
    element-absorb heal < 0): returns the case's value.
  * Every callee of the non-Attack path (func_080CCD50, func_0812F2A4, ...):
    records the call; the case asserts none is reached.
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
ADDRESS, EXTENT = 0x080C2314, 770
SOURCE, TARGET = EWRAM + 0x1000, EWRAM + 0x1200       # unit records (HP at +0x18, max HP at +0x1A)
KINDS, TOTAL, RAW, FLAGS = EWRAM + 0x2000, EWRAM + 0x2010, EWRAM + 0x2020, EWRAM + 0x2030
EQUIPMENT, MODE, CHANCE = 0x2A, 0, 95
SENTINEL = 0xEEEE
DAMAGE, HEALING = 0x15, 0x26
NATIVE = {"func_080C7EA4": 0x080C7EA4, "func_080C8280": 0x080C8280}
UNREACHED = ("func_080CCD50", "func_0812F2A4", "func_0812F328", "func_0812F34C",
             "func_0812F358", "func_0812F39C", "func_08130FBC", "func_08131378",
             "func_08131B20", "func_08133988")


def behaviours(m):
    """The stub behaviours for one machine; calls are logged in m.calls."""
    def chance(m):
        m.calls.append(("func_0812E0BC", m.reg(0), m.reg(1), m.reg(2), m.reg(3), m.stack_arg(0)))
        m.set_reg(0, CHANCE)

    def effect(m):
        m.calls.append(("func_08130200", m.reg(0), m.reg(1), m.reg(2), m.reg(3),
                        m.stack_arg(0), m.stack_arg(1)))
        m.set_reg(0, m.value)

    def unreached(name):
        def stub(m):
            m.calls.append((name,))
            m.set_reg(0, 0)
        return stub
    table = {"func_0812E0BC": chance, "func_08130200": effect}
    table.update({name: unreached(name) for name in UNREACHED})
    return table


def machines(rom, fixed_obj):
    original = Machine(rom)
    for name, behaviour in behaviours(original).items():
        original.stub(address_of(name, {}), behaviour)
    fixed = Machine(rom)
    entry = install_fixed(fixed, fixed_obj, {**behaviours(fixed), **NATIVE})
    return (original, ADDRESS), (fixed, entry)


def attack(m, entry, hp, max_hp, value):
    """func_080C2314(source, target, 0, EQUIPMENT, kinds, total, raw, flags, MODE)."""
    m.calls, m.value = [], value
    m.uc.mem_write(SOURCE, bytes(0x100))
    m.uc.mem_write(TARGET, bytes(0x100))
    m.w16(SOURCE + 0x18, 80)
    m.w16(SOURCE + 0x1A, 80)
    m.w16(TARGET + 0x18, hp)
    m.w16(TARGET + 0x1A, max_hp)
    for k in range(3):
        m.w16(KINDS + 2 * k, SENTINEL)
    m.w16(TOTAL, SENTINEL)
    m.w16(RAW, SENTINEL)
    m.w8(FLAGS, 0)
    count = m.call(entry, SOURCE, TARGET, 0, EQUIPMENT, KINDS, TOTAL, RAW, FLAGS, MODE) & 0xFF
    kinds = [m.u16(KINDS + 2 * k) for k in range(3)]
    return {"count": count, "kind": hex(kinds[0]) if kinds[0] != SENTINEL else None,
            "kinds 1-2 untouched": kinds[1:] == [SENTINEL, SENTINEL],
            "total": m.s16(TOTAL), "raw": m.s16(RAW), "flags": m.u8(FLAGS)}


def intended(hp, max_hp, value):
    """The rule the clamp implements for damage: the effect is the HP change
    the attack really makes.  Damage is positive, healing negative."""
    effect = hp - min(max(hp - value, 0), max_hp)
    if effect == 0:
        return {"count": 0, "total": 0}
    if effect > 0:
        return {"count": 1, "kind": hex(DAMAGE), "total": effect + CHANCE}
    return {"count": 1, "kind": hex(HEALING), "total": effect - CHANCE}


def compare(c, label, result, want):
    c.check(label, {k: result[k] for k in want}, want)


def check_calls(c, m, label):
    c.check(f"{label} callees: hit chance and effect for action 0 only",
            [call[0] for call in m.calls], ["func_0812E0BC", "func_08130200"])
    c.check(f"{label} effect requested as func_08130200(source, target, 0, {EQUIPMENT:#x}, 0, 2)",
            tuple(map(hex, m.calls[1][1:])) if len(m.calls) > 1 else None,
            tuple(map(hex, (SOURCE, TARGET, 0, EQUIPMENT, 0, 2))))


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
          f"[{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    c = Checks()
    (original, rom_entry), (fixed, fixed_entry) = machines(rom, fixed_obj)

    hp, max_hp, value = 50, 100, -80
    print(f"\n1. Trigger: an Attack the target absorbs for {-value} HP; it has {hp}/{max_hp} HP,")
    print(f"   so only {max_hp - hp} HP can be restored (hit chance {CHANCE}).")
    rom_result = attack(original, rom_entry, hp, max_hp, value)
    fixed_result = attack(fixed, fixed_entry, hp, max_hp, value)
    print(f"   ROM    {rom_result}")
    print(f"   BUGFIX {fixed_result}")
    check_calls(c, original, "ROM   ")
    check_calls(c, fixed, "BUGFIX")
    compare(c, "ROM    clamps to +(max - hp) and reports damage: kind 0x15, total (max - hp) + chance",
            rom_result, {"count": 1, "kind": hex(DAMAGE), "total": (max_hp - hp) + CHANCE,
                         "raw": value + CHANCE, "kinds 1-2 untouched": True})
    compare(c, "BUGFIX clamps to -(max - hp) and reports healing: kind 0x26, total (hp - max) - chance",
            fixed_result, {"count": 1, "kind": hex(HEALING), "total": (hp - max_hp) - CHANCE,
                           "raw": value - CHANCE, "kinds 1-2 untouched": True})
    c.check("the two totals have the same size and opposite signs",
            (abs(rom_result["total"]) == abs(fixed_result["total"]),
             rom_result["total"] > 0 > fixed_result["total"]), (True, True))
    c.check("BUGFIX equals the intended rule", {k: fixed_result[k] for k in intended(hp, max_hp, value)},
            intended(hp, max_hp, value))
    c.check("ROM    equals the intended rule", {k: rom_result[k] for k in intended(hp, max_hp, value)}
            == intended(hp, max_hp, value), False)

    cases = [("2. Non-trigger: a heal no larger than the missing HP (50/100 HP, absorbs 30)", 50, 100, -30),
             ("3. Non-trigger: ordinary damage (50/100 HP, 30 damage)", 50, 100, 30),
             ("4. Non-trigger: overkill (50/100 HP, 80 damage): the faulty line runs, then\n"
              "   remaining < 0 replaces its result with hp", 50, 100, 80),
             ("5. Non-trigger: the target absorbs at full HP (100/100 HP, absorbs 30): no effect", 100, 100, -30)]
    for title, hp, max_hp, value in cases:
        print(f"\n{title}.")
        rom_result = attack(original, rom_entry, hp, max_hp, value)
        fixed_result = attack(fixed, fixed_entry, hp, max_hp, value)
        print(f"   ROM    {rom_result}")
        print(f"   BUGFIX {fixed_result}")
        check_calls(c, original, "ROM   ")
        check_calls(c, fixed, "BUGFIX")
        c.check("ROM and BUGFIX return and store the same", rom_result, fixed_result)
        c.check("both equal the intended rule", {k: rom_result[k] for k in intended(hp, max_hp, value)},
                intended(hp, max_hp, value))
    c.finish()


if __name__ == "__main__":
    main()
