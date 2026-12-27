#!/usr/bin/env python3
"""func_080902CC divides 0 by 0 for each letter that stands at its place, and writes behind its array.

    python3 docs/bugs/080902CC/repro.py [path/to/baserom.bin]

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

ROM code and data that run unchanged: func_08090A80 and func_08090BBC, which set up the two
texts, their letter tables, func_080902CC in all nine phases, the random numbers and the
division and floating-point routines.

Stubs: memory allocation, decompression, transfers, sound and palette fades.  A fade counts
as finished as soon as it is asked for, except in the last scene, where the first one is
made to last 10 passes longer than the slide.  The sprite drawing func_08001F34 only
records its arguments.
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
# ---------------------------------------------------------------------------
# The case
# ---------------------------------------------------------------------------
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

ADDRESS, EXTENT = 0x080902CC, 1972
RUNTIME = {"__divsi3": 0x081426B8, "__modsi3": 0x08142950, "__floatsidf": 0x0814383C,
           "__muldf3": 0x081430F0, "__fixdfsi": 0x081438BC}
NATIVE = {"func_08002804", *RUNTIME}           # everything else that is called is a stub
DRAW, FADE_DONE = 0x08001F34, 0x081485D4
SETUP_CALLS = (0x08005318, 0x08000A98, 0x08000BAC)
ALLOCATE, PALETTE, COPY_POINTER = 0x08022840, 0x080CBABC, 0x0836D4BC
STATE, HEAP = EWRAM + 0x20000, EWRAM + 0x28000
ENTRIES, MOTION, PHASE = 12, 236, 676          # offsets in DisplayState
SPLIT, COUNT = 0x0200F498, 0x0200F49C
DIVISION_SITES = (0x080904A4, 0x08090530)      # step = distance / |distance|, left and right side
LEFT_SITE, RIGHT_SITE = DIVISION_SITES

# set-up function, letters, letter table, 0 / 0 on the left and on the right
TEXTS = (
    ("14 letters", 0x08090A80, 14, 0x083941E0, 8, 69),
    ("11 letters", 0x08090BBC, 11, 0x08394288, 6, 5),
)

_config_symbols = data_symbols


def data_symbols():
    """The harness's symbol table plus the division and floating-point routines."""
    return {**_config_symbols(), **RUNTIME}


class Effect:
    """One machine that plays the whole effect and keeps what it did."""

    def __init__(self, rom, names, fixed_obj=None, fade_busy=0):
        m = self.m = Machine(rom)
        self.draws, self.zero, self.outside = [], [], []
        quiet = lambda m: m.set_reg(0, 0)
        behaviour = {DRAW: self.record, FADE_DONE: self.fade_done}
        self.fade_busy = fade_busy
        self.entry = ADDRESS
        if fixed_obj:
            # the ROM's own function must not run in this machine
            m.stub(ADDRESS, lambda m: sys.exit("the ROM's function ran in the BUGFIX machine"))
            self.entry = install_fixed(m, fixed_obj, {
                n: RUNTIME.get(n) or int(n[-8:], 16) if n in NATIVE
                else behaviour.get(int(n[-8:], 16), quiet) for n in names})
        else:
            for n in names - NATIVE:
                m.stub(int(n[-8:], 16), behaviour.get(int(n[-8:], 16), quiet))
        for address in SETUP_CALLS:
            m.stub(address, quiet)
        m.stub(ALLOCATE, lambda m: m.set_reg(0, HEAP))
        if PALETTE not in m.stubs:
            m.stub(PALETTE, quiet)
        m.stub(m.u32(COPY_POINTER) & ~1, quiet)
        m.uc.hook_add(UC_HOOK_CODE, self.divide, begin=RUNTIME["__divsi3"], end=RUNTIME["__divsi3"])

    def record(self, m):
        self.draws[-1].append((m.reg(0), m.reg(1), m.reg(2), m.reg(3), m.stack_arg(4), m.stack_arg(6)))

    def fade_done(self, m):
        m.set_reg(0, self.fade_busy == 0)
        self.fade_busy = max(0, self.fade_busy - 1)

    def divide(self, uc, address, size, _):
        if self.m.reg(1) == 0:
            self.zero.append(((uc.reg_read(UC_ARM_REG_LR) & ~1) - 4, self.m.reg(0)))

    def access(self, uc, kind, address, size, value, _):
        """Accesses of phase 3 to state->first (entries[-1].x) and behind entries[14]."""
        offset = address - STATE
        if 0 <= offset < 4 or MOTION <= offset < MOTION + 14 * 24:
            self.outside.append(offset)

    def play(self, setup):
        m = self.m
        m.call(setup, STATE)
        self.slide, passes = 0, 0
        self.after_slide = None
        while True:
            phase = m.u16(STATE + PHASE)
            self.draws.append([])
            hook = m.uc.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, self.access) if phase == 3 else None
            going = m.call(self.entry, STATE) & 0xFF
            if hook is not None:
                m.uc.hook_del(hook)
                self.slide += 1
                if m.u16(STATE + PHASE) != 3:
                    self.after_slide = [m.s16(STATE + ENTRIES + 16 * j + 4) for j in range(14)]
            passes += 1
            if not going:
                return passes
            if passes > 5000:
                sys.exit("the effect does not end")


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes [{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    c = Checks()
    names = {name for _, _, name, local in fixed_obj[1] if not local and re.match(r"func_|__", name)}
    for title, setup, letters, table, left, right in TEXTS:
        original, fixed = Effect(rom, names), Effect(rom, names, fixed_obj)
        passes = original.play(setup), fixed.play(setup)
        print(f"{title}: {original.slide} passes of sliding, {passes[0]} in all")
        m = original.m
        sites = [site for site, _ in original.zero]
        c.check("letters, passes of the ROM and of BUGFIX", (m.u8(COUNT), passes[0] == passes[1]), (letters, True))
        c.check("ROM: divisions by 0 on the left, on the right, elsewhere",
                (sites.count(LEFT_SITE), sites.count(RIGHT_SITE), len(sites) - sites.count(LEFT_SITE) - sites.count(RIGHT_SITE)),
                (left, right, 0))
        c.check("ROM: their dividends", {dividend for _, dividend in original.zero}, {0})
        c.check("BUGFIX: divisions by 0", len(fixed.zero), 0)
        places = [struct.unpack_from("<h", rom, table - ROM_BASE + 12 * j + 8)[0] for j in range(letters)]
        c.check("all letters slide to their places, ROM and BUGFIX",
                (original.after_slide[:letters] == places, fixed.after_slide[:letters] == places), (True, True))
        c.check("ROM: accesses outside entries[14] while sliding", (len(original.outside) > 0, set(original.outside)),
                (True, {MOTION + 4}) if letters == 14 else (False, set()))
        c.check("BUGFIX: such accesses", len(fixed.outside), 0)
        differ = [k for k, (a, b) in enumerate(zip(original.draws, fixed.draws)) if a != b]
        c.check("passes in which ROM and BUGFIX draw differently", differ, [])
        c.check("letters are drawn, and they move",
                (max(map(len, original.draws)), len({tuple(d) for d in original.draws}) > 200), (letters, True))
    print("made up: 14 letters, and a fade that lasts 10 passes longer than the slide")
    original, fixed = Effect(rom, names, fade_busy=10), Effect(rom, names, fixed_obj, 10)
    passes = original.play(TEXTS[0][1]), fixed.play(TEXTS[0][1])
    c.check("ROM: accesses outside entries[14] (0 is state->first)", set(original.outside), {0, MOTION + 4})
    c.check("BUGFIX: such accesses, divisions by 0", (len(fixed.outside), len(fixed.zero)), (0, 0))
    c.check("same passes, same pictures", (passes[0] == passes[1], original.draws == fixed.draws), (True, True))
    c.finish()


if __name__ == "__main__":
    main()
