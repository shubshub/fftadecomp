#!/usr/bin/env python3
"""Behavioural case for func_08146864 and func_08146BB0: a palette cycle over a
colour range that starts at 0 never ends.

    python3 docs/bugs/08146864/repro.py [path/to/baserom.bin]

Runs the ORIGINAL functions from your ROM and the -DBUGFIX builds of
src/**/08146864.c and src/**/08146BB0.c under a Thumb emulator on the same
state, and compares both with an independent model (a list rotation).

  1, 2  the trigger: the ROM loop is followed for more than 65,536 passes, a
        full lap of its u16 index, with a bound on instructions, not on time;
  3     every palette script in the ROM: which can start at colour 0, and
        which create one of the two effects;
  4     every one of those effects, created by the ROM's own script command
        (func_080D4038) and run to its end;
  5     seeded random states.
Exits 0 when every assertion holds.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

Stubs (each callee entry is replaced by `bx lr` plus a Python behaviour):
  * func_08007138 (allocator) returns one fixed record;
  * func_0814224C, the `bx r2` that calls the memory-clear routine, clears it.
Everything else runs from the ROM.  IWRAM repeats every 32 KB, as on the GBA.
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
import ctypes, random
from unicorn import UC_PROT_ALL
from unicorn.arm_const import UC_ARM_REG_R5

CYCLE, INSERT = 0x08146864, 0x08146BB0          # effect handlers 2 and 4
EXTENT = {CYCLE: 842, INSERT: 220}
# The loop's test (cmp index, first), and the register that holds the index there.
LOOP = {CYCLE: (0x0814697A, UC_ARM_REG_R5), INSERT: (0x08146BF6, UC_ARM_REG_R1)}
COLORS, FADES = 0x03003860, 0x03003E68          # u16[]; 12-byte records: u16 color, u16 step[3], s8 delta[3], one more byte
IRQ_VECTOR = 0x03007FFC
EFFECT, SOURCE = EWRAM + 0x20000, EWRAM + 0x21000
RUN_COMMAND, ALLOCATE, CLEAR = 0x080D4038, 0x08007138, 0x0814224C
EFFECT_LIST, HANDLERS = 0x03003C60, 0x089A5CF8
START, START_VALUE, START_LIST = 0x080D4704, 0x080D4724, 0x080D4870    # start a palette script
SET_COLOR, SET_BANK = 0x080D47C8, 0x080D47DC                          # change a running script's first colour
SCRIPTS = range(0x08948000, 0x0894D800)         # where every script the game starts lies
REVERSE, REPEAT = 2, 4


class Gba(Machine):
    """The machine with IWRAM repeated every 32 KB."""

    def __init__(self, rom):
        super().__init__(rom)
        self.iwram = ctypes.create_string_buffer(0x8000)
        self.uc.mem_unmap(IWRAM, 0x8000)
        for k in range(0x100000 // 0x8000):
            self.uc.mem_map_ptr(IWRAM + 0x8000 * k, 0x8000, UC_PROT_ALL, ctypes.addressof(self.iwram))
        def allocate(m):
            m.set_reg(0, EFFECT)
        def clear(m):
            m.uc.mem_write(m.reg(0), bytes(m.reg(1)))
        self.stub(ALLOCATE, allocate)
        self.stub(CLEAR, clear)

    def runaway(self, function, laps):
        """Runs function(EFFECT) from the ROM until its loop test has seen more than
        `laps` times 65,536 indexes, or it returns.  -> (returned, indexes seen)."""
        site, register = LOOP[function]
        seen, limit = [], laps * 0x10000 + 32
        def test(uc, address, size, _):
            seen.append(uc.reg_read(register))
            if len(seen) >= limit:
                uc.emu_stop()
        hook = self.uc.hook_add(UC_HOOK_CODE, test, begin=site, end=site)
        self.set_reg(0, EFFECT)
        self.uc.reg_write(UC_ARM_REG_SP, STACK_TOP - 0x40)
        self.uc.reg_write(UC_ARM_REG_LR, RETURN | 1)
        self.uc.emu_start(function | 1, RETURN, count=200 * limit)
        self.uc.hook_del(hook)
        return self.uc.reg_read(UC_ARM_REG_PC) & ~1 == RETURN, seen


def effect(m, function, first, last, flags, length, delay, source=0):
    """The record func_08146FB8 / func_08147068 makes (step 4 checks this against the ROM's)."""
    m.uc.mem_write(EFFECT, bytes(0x2C))
    for offset, value in ((0, 1), (2, flags), (4, 2 if function == CYCLE else 4), (6, first), (8, last)):
        m.w16(EFFECT + offset, value)
    fields = ((0xC, length), (0xE, length), (0x10, delay), (0x12, delay)) if function == CYCLE else \
        ((0x14, length), (0x16, length), (0x18, delay), (0x1A, delay))
    for offset, value in fields:
        m.w16(EFFECT + offset, value)
    if function == CYCLE:
        m.w8(EFFECT + 0x1C, 1)
    else:
        m.w32(EFFECT + 0x1C, source)


def fill(m, seed):
    rng = random.Random(seed)
    m.uc.mem_write(COLORS, bytes(rng.randrange(256) for _ in range(0x400)))
    m.uc.mem_write(FADES, bytes(rng.randrange(256) for _ in range(12 * 0x200)))
    m.uc.mem_write(SOURCE, bytes(rng.randrange(256) for _ in range(0x400)))


def palette(m):
    """(the 512 colours, the 512 fade records)"""
    fades = bytes(m.uc.mem_read(FADES, 12 * 0x200))
    return [m.u16(COLORS + 2 * k) for k in range(0x200)], [fades[12 * k:][:12] for k in range(0x200)]


def rotate(values, first, last, flags, new=None):
    """One place up (REVERSE) or down; `new` comes in instead of the entry that leaves."""
    part = values[first:last + 1]
    part = [part[-1] if new is None else new] + part[:-1] if flags & REVERSE else \
        part[1:] + [part[0] if new is None else new]
    return values[:first] + part + values[last + 1:]


def model(m, function, ticks=1):
    """What `ticks` calls should leave: every `delay`-th call moves the range one place."""
    colors, fades = palette(m)
    flags, first, last = (m.u16(EFFECT + k) for k in (2, 6, 8))
    delay, timer, length, left = (m.u16(EFFECT + k) for k in
                                  ((0x10, 0x12, 0xC, 0xE) if function == CYCLE else (0x18, 0x1A, 0x14, 0x16)))
    source, step, active = m.u32(EFFECT + 0x1C), 0, 1
    for _ in range(ticks):
        timer -= 1
        if timer == 0:
            if function == CYCLE:
                colors = rotate(colors, first, last, flags)
                moved = rotate([f[:11] for f in fades], first, last, flags)
                fades = [new + old[11:] for new, old in zip(moved, fades)]       # the twelfth byte stays
            else:
                colors = rotate(colors, first, last, flags, m.u16(source + 2 * step))
                step += 1
            timer, left = delay, left - 1
        if left == 0:
            if flags & REPEAT:
                left, step = length, 0
            else:
                active = 0
                break
    return colors, fades, left, active


def result(m, function):
    return (*palette(m), m.u16(EFFECT + (0xE if function == CYCLE else 0x16)), m.u16(EFFECT))


def run(m, entry, function, ticks=1):
    for _ in range(ticks):
        m.call(entry, EFFECT)
        if not m.u16(EFFECT):
            break
    return result(m, function)


def calls(rom, targets):
    """{target: [the address of every direct BL to it in the ROM]}"""
    half = struct.unpack(f"<{ROM_SIZE // 2}H", rom)
    found = {target: [] for target in targets}
    for k in range(len(half) - 1):
        if half[k] & 0xF800 == 0xF000 and half[k + 1] & 0xF800 == 0xF800:
            offset = (half[k] & 0x7FF) << 12 | (half[k + 1] & 0x7FF) << 1
            offset -= (offset & 0x400000) << 1
            target = ROM_BASE + 2 * k + 4 + offset
            if target in found:
                found[target].append(ROM_BASE + 2 * k)
    return found


def scripts(rom):
    """{address: (first colour, count, commands)} for every ROM word that points into SCRIPTS.
    The first colour and the count are read as func_080D449C reads them, whatever the bytes are."""
    found = {}
    for word, in struct.iter_unpack("<I", rom):
        if word in SCRIPTS and word not in found:
            at = word - ROM_BASE
            commands = [struct.unpack_from("<BBHH", rom, at + 6 + 6 * k) for k in range(rom[at + 3])]
            found[word] = rom[at] + (0x100 if rom[at + 1] & 2 else 0), rom[at + 2], commands
    return found


def main():
    rom = load_rom()
    c, original, fixed, entry = Checks(), Gba(rom), Gba(rom), {}
    for k, function in enumerate((CYCLE, INSERT)):
        source, obj = build_pair(rom, function, EXTENT[function])
        print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
              f"[{function:08X}, {function + EXTENT[function]:08X})")
        code, functions = link(obj, SCRATCH + 0x1000 * k, lambda name: address_of(name, data_symbols()))
        fixed.load(SCRATCH + 0x1000 * k, code)
        entry[function] = SCRATCH + 0x1000 * k + functions[f"func_{function:08X}"][0]

    for number, function in ((1, CYCLE), (2, INSERT)):
        print(f"\n{number}. Trigger, func_{function:08X}: colours 0 to 13, direction flag set.")
        for m in (original, fixed):
            fill(m, 1)
            effect(m, function, 0, 13, REVERSE, 5, 1, SOURCE)
        original.w32(IRQ_VECTOR, 0x03001234)
        want = model(fixed, function)
        returned, seen = original.runaway(function, 1)
        c.check("ROM returned", returned, False)
        # The first pass copies into colour 13 and leaves index 12; the last correct one, pass 14, leaves 0xFFFF.
        c.check("ROM index after passes 1, 12, 13, 14, 15", [seen[k - 1] for k in (1, 12, 13, 14, 15)], [12, 1, 0, 0xFFFF, 0xFFFE])
        c.check("ROM index one lap of 65,536 passes later", [seen[k - 1 + 0x10000] for k in (1, 12, 13, 14, 15)],
                [12, 1, 0, 0xFFFF, 0xFFFE])
        c.check("ROM first colour it compares with, still", original.u16(EFFECT + 6), 0)
        c.check("ROM interrupt vector at 0x03007FFC overwritten", original.u32(IRQ_VECTOR) != 0x03001234, True)
        c.check("BUGFIX returns and equals the model", run(fixed, entry[function], function) == want, True)

    print("\n3. The game's palette scripts.")
    found = calls(rom, (START, START_VALUE, START_LIST, SET_COLOR, SET_BANK, 0x08146FB8, 0x08147068, 0x08147FD8, 0x08148034))
    c.check("handlers 2 and 4 of the effect table",
            [hex(struct.unpack_from("<I", rom, HANDLERS - ROM_BASE + 4 * k)[0] - 1) for k in (2, 4)], [hex(CYCLE), hex(INSERT)])
    c.check("calls that create handler 2", [hex(s) for s in found[0x08146FB8]], ["0x8148024"])
    c.check("calls of its caller", [hex(s) for s in found[0x08147FD8]], ["0x801d458", "0x801d468", "0x80d41f2"])
    c.check("calls that create handler 4", [hex(s) for s in found[0x08147068]], ["0x8148072"])
    c.check("calls of its caller", [hex(s) for s in found[0x08148034]], ["0x80d4214"])
    c.check("calls that start a script", [len(found[t]) for t in (START, START_VALUE, START_LIST)], [259, 49, 3])
    c.check("calls that change a script's first colour", [len(found[t]) for t in (SET_COLOR, SET_BANK)], [3, 7])
    every = scripts(rom)
    c.check("ROM words that point to a script or into the data around them", len(every), 279)
    c.check("those that give first colour 0, with their commands",
            {hex(a): [op for op, *_ in commands] for a, (first, _, commands) in every.items() if first == 0},
            {"0x894bdc8": [4]})
    jobs = []
    for address, (first, count, commands) in sorted(every.items()):
        if all(op <= 13 for op, *_ in commands):
            for k, (op, _, length, offset) in enumerate(commands):
                if op in (10, 11):
                    amount, reverse = rom[address - ROM_BASE + offset:][:2]
                    jobs.append((address, k, op, first, count, amount, bool(reverse), length))
    for op, function in ((10, CYCLE), (11, INSERT)):
        mine = [j for j in jobs if j[2] == op]
        c.check(f"command {op} (func_{function:08X}): uses, scripts, with the direction flag, lowest first colour",
                (len(mine), len({j[0] for j in mine}), sum(j[6] for j in mine), hex(min(j[3] for j in mine))),
                {10: (20, 12, 14, "0x61"), 11: (61, 38, 51, "0x61")}[op])
    c.check("their first colours that are a multiple of 16 (a change of bank could make those 0)",
            sorted({j[3] for j in jobs if j[3] % 16 == 0}), [])

    print("\n4. Each of these effects, created by the ROM's func_080D4038 and run to its end.")
    same = right = made = 0
    state = EWRAM + 0x22000
    for k, (address, index, op, first, count, amount, reverse, length) in enumerate(jobs):
        function = CYCLE if op == 10 else INSERT
        outcomes = []
        for m, start in ((original, function), (fixed, entry[function])):
            fill(m, 100 + k)
            m.w32(EFFECT_LIST + 4, 0)
            m.uc.mem_write(state, bytes(0x18))
            m.w32(state, address)
            m.w16(state + 4, first)
            m.w8(state + 6, count)
            m.w16(state + 0xA, index)
            m.call(RUN_COMMAND, state)
            ticks = m.u16(EFFECT + (0xC if op == 10 else 0x14)) * max(1, length)
            if m is original:
                record = bytes(m.uc.mem_read(EFFECT, 0x20))
                source = m.u32(EFFECT + 0x1C)
                effect(m, function, first, first + count - 1, REVERSE if reverse else 1, max(1, amount), max(1, length), source)
                made += record == bytes(m.uc.mem_read(EFFECT, 0x20))
                want = model(m, function, ticks)
            outcomes.append(run(m, start, function, ticks))
        same += outcomes[0] == outcomes[1]
        right += outcomes[0] == want
    c.check("effects made as this file's effect() makes them", made, len(jobs))
    c.check("ROM == BUGFIX, over the whole effect", same, len(jobs))
    c.check("ROM == model, over the whole effect", right, len(jobs))

    print("\n5. 400 seeded random states (first colour 1 to 511, both directions):")
    rng = random.Random(CYCLE)
    same = right = 0
    for k in range(400):
        function = rng.choice((CYCLE, INSERT))
        first = rng.randint(1, 511)
        last = rng.randint(first, min(511, first + rng.choice((0, 1, 15, 200))))
        flags, length, ticks = rng.choice((1, 2)) | rng.choice((0, REPEAT)), rng.randint(1, 4), rng.randint(1, 9)
        outcomes = []
        for m, start in ((original, function), (fixed, entry[function])):
            fill(m, 1000 + k)
            effect(m, function, first, last, flags, length, 1 + k % 3, SOURCE)
            want = model(m, function, ticks)
            outcomes.append(run(m, start, function, ticks))
        same += outcomes[0] == outcomes[1]
        right += outcomes[0] == want
    c.check("ROM == BUGFIX", same, 400)
    c.check("ROM == model", right, 400)
    c.finish()


if __name__ == "__main__":
    main()
