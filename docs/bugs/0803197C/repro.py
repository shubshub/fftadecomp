#!/usr/bin/env python3
"""Behavioural case for func_0803197C: state 47 overwrites its own state 0x0D with 0x30.

    python3 docs/bugs/0803197C/repro.py [path/to/baserom.bin]

Runs the ORIGINAL function bytes from your ROM and the -DBUGFIX build of
src/**/0803197C.c under a Thumb emulator, from the same hand-built memory
states.  func_0803197C is the state machine of the world map, task 0 of the
map's task runner data_03002720: one call is one pass of a 256-entry state
switch on *state (the task's flag byte).  The function is 13 KB; this case
runs only the paths named below.

State 47 waits for task 1 (func_080447B4, installed by state 46) and acts on
its result once task 1's phase byte (data_03002720.flags[1]) is 4.  When
task 1 left nothing selected (field_a4, field_ae, field_ad, field_ac and
reason all 0) and entries are pending (panel->field_8b != 0), the ROM runs
the block that starts their playback, which stores state 0x0D (0x08033C90),
and then falls into the plain return below it, which stores state 0x30
(0x08033CC2, through the store at 0x08034A8E).  The same block in state 5,
and in the other half of state 47, ends there (a break, an else-if).  The
BUGFIX build adds the break.

Sections 1-2 are the trigger (with field_aa 0 and 2).  Section 3 continues
the ROM's run for two more passes (state 0x30, then state 5) and shows the
entries are deferred, not lost: state 5 stores 0x0D on the third pass, with
field_8b untouched, after state 0x30 has re-enabled the panel.  Sections 4-6
are non-trigger states where both builds agree: nothing pending; task 1 not
finished (the other half's copy of the block, with its else-if); state 5's
copy (with its break).  Exits 0 when every assertion holds.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

The source's two local s8[10] initialisers compile to 20 bytes of .rodata,
which the ROM holds at 0x08149998: the default build is linked with .rodata
there, and the case checks that both builds' .rodata equal those ROM bytes.

ROM code that runs unchanged: the function's jump table (0x080319A4),
func_0804413C (panel->state = 4), func_08035844 (panel enabled = its
argument, modes[1] = 0, then a draw) and func_080358B0 (enabled = its
argument, modes[1] = 6, then a draw).

Stubs (each entry is replaced by `bx lr` plus a Python behaviour):
  * func_081417E8 (the song playing): returns 12, so state 0x30 does not
    restart song 12.
  * func_0804C4D4 and func_0804C598 (the two draws), func_08038B58,
    func_080365B8, func_08036D44, func_0803701C (the common tail),
    func_081416DC, func_08141540, func_08037428: logged.
  * Every other callee, memcpy and __umodsi3: records the call; the case
    asserts none is reached.

Memory the case builds (everything else is zero):
  * g_state_03002810 -> MenuState at 0x02030000; +4 -> Panel at 0x02031000.
  * data_03002720.flags (+0xC) -> 0x02032000: flags[0] is the `state` argument,
    flags[1] task 1's phase.
  * Panel: flags byte 0 = locked | highlight | visible (enabled clear, as state
    46 leaves it); field_8b = 3 with choices 0x01, 0x82, 0x03; field_a4,
    field_ac, field_ad, field_ae, reason = 0; field_aa as given.
  * MenuState: field_910 = 7 (stale), modes[0..2] = 0, slots[0].state = 0.
  * data_030009E0 .first/.second mode = 5; data_0201F460-64 = 0xEE, a
    sentinel, so that every store to them shows (state 46 leaves 5 in
    data_0201F460).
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
ADDRESS, EXTENT = 0x0803197C, 13080
RODATA, RODATA_SIZE = 0x08149998, 20
MEMCPY, UMODSI3 = 0x081443FC, 0x08142B28
MENU_PTR = 0x03002810                  # g_state_03002810
MENU, PANEL, FLAGS = EWRAM + 0x30000, EWRAM + 0x31000, EWRAM + 0x32000
TASKS = 0x03002720                     # data_03002720 (Table): u8 *flags at +0xC
ANIM = 0x030009E0                      # data_030009E0: .first at +0x9A, .second at +0xE6 (mode: low 3 bits)
RET = 0x0201F460                       # data_0201F460..data_0201F464
KEYS = 0x03000000                      # data_03000000[0..2]
SENTINEL = 0xEE
# MenuState fields
FIELD_80, FIELD_910, SLOT0_STATE, MODES = 0x80, 0x910, 0x984 + 3, 0xF3D
# Panel fields
REASON, FIELD_8B, CHOICES, FIELD_8C, PSTATE = 0x67, 0x8B, 0x6C, 0x8C, 0x8E
FIELD_A4, FIELD_AA, FIELD_AC, FIELD_AD, FIELD_AE = 0xA4, 0xAA, 0xAC, 0xAD, 0xAE
ENABLED, LOCKED, HIGHLIGHT, VISIBLE = 0x01, 0x02, 0x20, 0x40
NATIVE = {"func_0804413C": 0x0804413C, "func_08035844": 0x08035844, "func_080358B0": 0x080358B0}
DRAWS = {"func_0804C4D4": 0x0804C4D4, "func_0804C598": 0x0804C598}   # called by the native two
LOGGED = ("func_08038B58", "func_080365B8", "func_08036D44", "func_0803701C", "func_081416DC",
          "func_08141540", "func_08037428")
TAIL = ["func_08038B58", "func_080365B8", "func_08036D44", "func_0803701C"]
BLOCK = ["func_0804413C", "func_08035844", "func_0804C4D4"]
RUNTIME = {"memcpy": MEMCPY, "__umodsi3": UMODSI3}
_config_symbols = data_symbols
_harness_parse_elf = parse_elf


def data_symbols():
    """The harness's symbol table, plus the .rodata placement and the runtime."""
    return {**_config_symbols(), ".rodata": RODATA, **RUNTIME}


def parse_elf(data):
    """The harness's parser, with the .rodata section symbol named: it has no
    name of its own, and section_check() verifies every unnamed reference is to
    .rodata."""
    text, relocs, functions = _harness_parse_elf(data)
    return text, [(o, k, ".rodata" if n == "" else n, l) for o, k, n, l in relocs], functions


def section_check(data):
    """(.rodata bytes, whether every relocation against an unnamed symbol targets .rodata)."""
    shoff, = struct.unpack_from("<I", data, 0x20)
    shnum, shstrndx = struct.unpack_from("<HH", data, 0x30)
    sections = [struct.unpack_from("<10I", data, shoff + 40 * k) for k in range(shnum)]
    def string(table, offset):
        start = sections[table][4] + offset
        return data[start:data.index(b"\0", start)].decode()
    names = [string(shstrndx, sec[0]) for sec in sections]
    rodata_index = names.index(".rodata")
    rodata = data[sections[rodata_index][4]:][:sections[rodata_index][5]]
    symtab = next(sec for sec in sections if sec[1] == 2)
    ok = True
    for sec in sections:
        if sec[1] == 9:
            for k in range(sec[5] // 8):
                _, info = struct.unpack_from("<II", data, sec[4] + 8 * k)
                name, _, _, _, _, shndx = struct.unpack_from("<IIIBBH", data, symtab[4] + 16 * (info >> 8))
                ok &= name != 0 or shndx in (rodata_index, sec[7])
    return bytes(rodata), ok


def behaviours(fixed_obj):
    def logged(name):
        return lambda m: m.log.append(name)

    def song(m):
        m.log.append("func_081417E8")
        m.set_reg(0, 12)

    def unreached(name):
        def stub(m):
            m.log.append(("UNREACHED", name))
            m.set_reg(0, 0)
        return stub
    table = {name: unreached(name) for _, _, name, local in fixed_obj[1]
             if (name.startswith("func_") or name in RUNTIME) and not local}
    table.update({name: logged(name) for name in LOGGED + tuple(DRAWS)})
    table["func_081417E8"] = song
    for name in NATIVE:
        table.pop(name, None)
    return table


def machines(rom, fixed_obj):
    table = behaviours(fixed_obj)
    original = Machine(rom)
    for name, behaviour in table.items():
        original.stub(address_of(name, RUNTIME), behaviour)
    fixed = Machine(rom)
    entry = install_fixed(fixed, fixed_obj, {**table, **NATIVE})
    for name, address in DRAWS.items():        # the native callees' own calls, in the ROM image
        fixed.stub(address, table[name])
    for m in (original, fixed):                 # log entry to the ROM code that runs natively
        for name, address in NATIVE.items():
            m.uc.hook_add(UC_HOOK_CODE, lambda uc, a, size, n: n[0].log.append(n[1]), (m, name),
                          begin=address, end=address)
    return (original, ADDRESS), (fixed, entry)


def prepare(m, state, phase=4, pending=3, field_aa=0, flags0=LOCKED | HIGHLIGHT | VISIBLE):
    """The hand-built state of the docstring."""
    m.log = []
    for base, size in ((MENU, 0xF40), (PANEL, 0xB0), (FLAGS, 8), (ANIM, 0x100), (KEYS, 6)):
        m.uc.mem_write(base, bytes(size))
    m.uc.mem_write(RET, bytes([SENTINEL]) * 5)
    m.w32(MENU_PTR, MENU)
    m.w32(MENU + 4, PANEL)
    m.w32(TASKS + 0xC, FLAGS)
    m.w8(FLAGS, state)
    m.w8(FLAGS + 1, phase)
    m.w8(PANEL, flags0)
    m.w8(PANEL + FIELD_8B, pending)
    m.uc.mem_write(PANEL + CHOICES, bytes([0x01, 0x82, 0x03][:pending]))
    m.w8(PANEL + FIELD_AA, field_aa)
    m.w8(MENU + FIELD_910, 7)
    for offset in (0x9A, 0xE6):
        m.w8(ANIM + offset, 5)


def step(m, entry):
    """One pass: func_0803197C(0, &flags[0])."""
    m.log = []
    m.call(entry, 0, FLAGS)
    flags0 = m.u8(PANEL)
    return {"state": hex(m.u8(FLAGS)),
            "panel": {"enabled": flags0 & 1, "locked": flags0 >> 1 & 1, "highlight": flags0 >> 5 & 1,
                      "visible": flags0 >> 6 & 1, "state": m.u8(PANEL + PSTATE) & 7},
            "field_8b": m.u8(PANEL + FIELD_8B), "field_910": m.u8(MENU + FIELD_910),
            "modes": [m.u8(MENU + MODES + k) for k in range(3)],
            "anim": [m.u8(ANIM + 0x9A) & 7, m.u8(ANIM + 0xE6) & 7],
            "data_0201F460": [hex(m.u8(RET + k)) for k in range(5)],
            "calls": [c for c in m.log if not isinstance(c, tuple)],
            "unreached": [c[1] for c in m.log if isinstance(c, tuple)]}


def run_both(pair, **state):
    results = []
    for m, entry in pair:
        prepare(m, **state)
        results.append(step(m, entry))
    return results


def show(results, keys=("state", "modes", "data_0201F460")):
    for label, result in zip(("ROM   ", "BUGFIX"), results):
        print(f"   {label} " + "; ".join(f"{k} {result[k]}" for k in keys))


def without(result, *names):
    return {k: v for k, v in result.items() if k not in names}


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
          f"[{ADDRESS:08X}, {ADDRESS + EXTENT:08X}), .rodata linked at {RODATA:08X}")
    c = Checks()
    rom_rodata = rom[RODATA - ROM_BASE:][:RODATA_SIZE]
    for label, defines in (("default", ()), ("BUGFIX ", ("BUGFIX",))):
        rodata, unnamed_ok = section_check(compile_source(source, defines))
        c.check(f"{label} .rodata ({len(rodata)} bytes) equals the ROM at {RODATA:08X}; unnamed relocations "
                f"are .text or .rodata", (rodata == rom_rodata, unnamed_ok), (True, True))
    half = lambda a: struct.unpack_from("<H", rom, a - ROM_BASE)[0]
    c.check("ROM 0x08033C90: movs r0, #0x0d ; ldr r3, [sp, #0x2c] ; strb r0, [r3]",
            [hex(half(0x08033C90 + 2 * k)) for k in range(3)], ["0x200d", "0x9b0b", "0x7018"])
    c.check("ROM 0x08033CC2: movs r0, #0x30, then bl to 0x08034A8E: ldr r2, [sp, #0x2c] ; strb r0, [r2]",
            [hex(half(0x08033CC2)), hex(half(0x08034A8E)), hex(half(0x08034A90))], ["0x2030", "0x9a0b", "0x7010"])
    pair = machines(rom, fixed_obj)
    rom_machine, rom_entry = pair[0]
    block = {"panel": {"enabled": 0, "locked": 0, "highlight": 0, "visible": 0, "state": 4},
             "field_8b": 3, "field_910": 0, "anim": [6, 6], "unreached": []}

    def keys(result, want):
        return {k: result[k] for k in want}

    print("\n1. Trigger: state 47, task 1 finished (phase 4), nothing selected, 3 entries pending,")
    print("   field_aa 0.")
    results = run_both(pair, state=47)
    show(results)
    for label, result in zip(("ROM   ", "BUGFIX"), results):
        c.check(f"{label} runs the playback block: highlight, visible, locked, enabled off; panel state 4;"
                " anim modes 6; field_910 0; field_8b kept", keys(result, block), block)
        c.check(f"{label} calls: the block's two, the draw, the common tail", result["calls"], BLOCK + TAIL)
    c.check("ROM    then runs the plain return: state 0x30, modes[0] = 1, data_0201F460 = 5",
            keys(results[0], ("state", "modes", "data_0201F460")),
            {"state": "0x30", "modes": [1, 0, 0], "data_0201F460": ["0x5"] + ["0xee"] * 4})
    c.check("BUGFIX stops at state 0x0D; modes[0] and data_0201F460 untouched",
            keys(results[1], ("state", "modes", "data_0201F460")),
            {"state": "0xd", "modes": [0, 0, 0], "data_0201F460": ["0xee"] * 5})
    c.check("ROM and BUGFIX differ only in state, modes and data_0201F460",
            without(results[0], "state", "modes", "data_0201F460"),
            without(results[1], "state", "modes", "data_0201F460"))
    fixed_after_one = results[1]

    print("\n2. Trigger with field_aa 2 (task 1 found an entry on the same slot).")
    results = run_both(pair, state=47, field_aa=2)
    show(results)
    c.check("ROM    state 0x30, modes[0] stays 0 (field_aa != 0), data_0201F460 = 5",
            keys(results[0], ("state", "modes", "data_0201F460")),
            {"state": "0x30", "modes": [0, 0, 0], "data_0201F460": ["0x5"] + ["0xee"] * 4})
    c.check("BUGFIX state 0x0D", keys(results[1], ("state", "modes", "data_0201F460")),
            {"state": "0xd", "modes": [0, 0, 0], "data_0201F460": ["0xee"] * 5})

    print("\n3. The ROM's next two passes, from section 1's ROM state (field_aa 0).")
    prepare(rom_machine, state=47)
    step(rom_machine, rom_entry)
    second = step(rom_machine, rom_entry)
    print(f"   pass 2 (state 0x30): state {second['state']}; panel {second['panel']}; modes {second['modes']};"
          f" calls {second['calls']}")
    c.check("pass 2, state 0x30: back to data_0201F460 = 5; highlight and visible on; func_080358B0(1)"
            " re-enables the panel and sets modes[1] = 6; song 12 already playing",
            keys(second, ("state", "panel", "modes", "calls", "unreached")),
            {"state": "0x5", "panel": {"enabled": 1, "locked": 0, "highlight": 1, "visible": 1, "state": 4},
             "modes": [1, 6, 0], "calls": ["func_081417E8", "func_080358B0", "func_0804C598"] + TAIL,
             "unreached": []})
    third = step(rom_machine, rom_entry)
    print(f"   pass 3 (state 5):    state {third['state']}; panel {third['panel']}; modes {third['modes']};"
          f" field_8b {third['field_8b']}")
    c.check("pass 3, state 5: its copy of the block starts the playback, state 0x0D, field_8b still 3",
            keys(third, ("state",) + tuple(block) + ("calls",)),
            {"state": "0xd", **block, "calls": BLOCK + TAIL})
    c.check("after pass 3 the ROM matches the BUGFIX build after pass 1, except modes[0] = 1 and"
            " data_0201F460 = 5 left by the plain return",
            (without(third, "modes", "data_0201F460"), third["modes"], third["data_0201F460"]),
            (without(fixed_after_one, "modes", "data_0201F460"), [1, 0, 0], ["0x5"] + ["0xee"] * 4))

    cases = [("4. Non-trigger: state 47, phase 4, nothing selected, nothing pending: the plain return",
              dict(state=47, pending=0),
              {"state": "0x30", "modes": [1, 0, 0], "data_0201F460": ["0x5"] + ["0xee"] * 4,
               "panel": {"enabled": 0, "locked": 0, "highlight": 1, "visible": 1, "state": 0}, "calls": TAIL}),
             ("5. Non-trigger: state 47, task 1 still running (phase 2), 3 pending: the other half's\n"
              "   copy of the block, which an else-if ends",
              dict(state=47, phase=2),
              {"state": "0xd", "modes": [0, 0, 0], "data_0201F460": ["0xee"] * 5, **block,
               "calls": BLOCK + TAIL}),
             ("6. Non-trigger: state 5, panel enabled, 3 pending: state 5's copy, which a break ends",
              dict(state=5, flags0=ENABLED | LOCKED | HIGHLIGHT | VISIBLE),
              {"state": "0xd", "modes": [0, 0, 0], "data_0201F460": ["0xee"] * 5, **block,
               "calls": BLOCK + TAIL})]
    for title, state, want in cases:
        print(f"\n{title}.")
        results = run_both(pair, **state)
        show(results)
        c.check("ROM and BUGFIX: identical", results[0], results[1])
        c.check("as expected", keys(results[0], want), want)
    c.finish()


if __name__ == "__main__":
    main()
