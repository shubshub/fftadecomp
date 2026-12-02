#!/usr/bin/env python3
"""Behavioural case for func_080C2940: a missing break doubles every entry, and a sort test reads the
wrong result.

    python3 docs/bugs/080C2940/repro.py [path/to/baserom.bin]

Runs the ORIGINAL function bytes from your ROM and the -DBUGFIX build of src/**/080C2940.c under a
Thumb emulator, from the same memory states.

Bug 1, the key switch (mode & 0x7F == 3): case 3 has no break, so after inserting an entry into the
ordering tree keyed by stat 0x15 it runs on into case 1 and inserts it again keyed by stat 0x18.  The
ROM's tree holds two nodes per entry and OUT lists every entry twice.  With seven entries the tree
walk writes a fourteenth node pointer one word past the thirteen-slot node buffer (the case lets that
write through), and the fourteenth copy into OUT stores its owner over OUT's count, which is where
out->entries[13] would begin; the emulation stops at that store.  The BUGFIX build inserts each entry
once, keyed by stat 0x15.

Bug 2, the side-0 sort: its first test, "result J lists effect 0x10, so it keeps its place", reads
result I of the entry (I the entry's index in the group) where it means result J.  At group index 1,
with A (effect 0x10) and B (an HP heal):
  * A then B: the ROM tests B, so A loses its place and B is moved ahead; BUGFIX keeps A first.
  * B then A: the ROM tests A, so it skips the pair and B stays first; BUGFIX moves A ahead.
At group index 0 with two results, result I is the only result J, and both builds move A ahead.

Every case drives func_080C2940 as func_080C045C calls it: mode 8 with side 1 (bl at 0x080C077C)
and mode 0x87 with side 0 (0x080C078A); mode 1 is a direct non-trigger call.  Non-trigger states
give identical results.  Exits 0 when every assertion holds; an assertion that the ROM shows each bug
fails if it does not.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp, $HOME/agbcc/gcc/agbcc (override with
    AGBCC) and arm-none-eabi-as (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship with this file.  FFTA_ROOT
    overrides the repository root.

ROM code that runs unchanged: the ordering tree (func_080C799C, func_080C7AB4, func_080C7BC8 /
func_080C7B9C and their walkers func_080C7D70 / func_080C7D18 with func_080C7E68, func_080C7B78,
func_080C7908 and func_080C7DC8), the record getter func_080C7EA4, the effect-kind table lookup
func_08133970, func_08022840 / func_08022854 / func_08022868, the division runtimes, agbcc's
_call_via_rN thunks and the boot IWRAM image's clear and copy (copied to 0x03005E78 as
func_08002768 does).

Stubs (each entry is replaced by `bx lr` plus a Python behaviour):
  * func_08007138 / func_08007170 (the arena allocator): a fresh zeroed block with 16 free bytes
    after it, and its release.  A write into the arena outside a live block, or past OUT, stops
    the run, except that case 3 records the word after the node buffer and goes on.  A word store
    over OUT's halfword count also stops the run.
  * func_08002804 (the random number generator) and func_080C13C8: return 0 and are recorded.
  * The nine status predicates of mode 4 (func_080CD8FC, ...): recorded; no case reaches them.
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
from collections import Counter
from unicorn import UC_HOOK_MEM_WRITE

ADDRESS, EXTENT = 0x080C2940, 2430
CALL_VIA = 0x08142244                  # agbcc's _call_via_rN = CALL_VIA + 4 * N (bx rN ; nop)
MODSI3, UDIVSI3 = 0x08142950, 0x08142AB0
CLEAR, CLEAR_IMAGE = 0x03005E78, (0x08A38A2C, 0x08A38ADC)   # func_08002768 copies the image there
UNITS = EWRAM + 0x0100                 # Unit080C2940 {actor}: 4 bytes each
RECORDS = EWRAM + 0x1000               # the units' records, 0x100 bytes each (func_080C7EA4 reads them)
CONTEXT = EWRAM + 0x10000              # Context080C2940: unit at +4, groups[2] at +0x5C
OUT = EWRAM + 0x18000                  # the caller's Group080C2940 (0x290C bytes)
HEAP, HEAP_SIZE = EWRAM + 0x20000, 0x8000   # the stubbed arena
GROUP_SIZE, ENTRY_SIZE, RESULT_SIZE = 0x290C, 0x328, 0x14
GROUP_COUNT, ENTRY_COUNT = 0x2908, 0x324     # u16 counts
SELF = 15                              # context->unit: a unit outside the group, at full HP
INSERT, WALK_CALLBACK = 0x080C7AB4, 0x080C7E68
WALK_RETURN = 0x080C3094               # r0 = the node count func_080C7B9C / func_080C7BC8 returned
COPY_OWNER_STORE = 0x080C30D2          # str: out->entries[out->count].owner = entry->owner
BUG2_SITE = 0x080C2D66                 # r0 = the result whose effects the side-0 sort tests first
NATIVE = {"func_08022840": 0x08022840, "func_08022854": 0x08022854, "func_08022868": 0x08022868,
          "func_080C799C": 0x080C799C, "func_080C7AB4": INSERT, "func_080C7B9C": 0x080C7B9C,
          "func_080C7BC8": 0x080C7BC8, "func_080C7B78": 0x080C7B78, "func_080C7908": 0x080C7908,
          "func_080C7EA4": 0x080C7EA4, "func_08133970": 0x08133970,
          "_call_via_r2": CALL_VIA + 8, "_call_via_r3": CALL_VIA + 12,
          "__modsi3": MODSI3, "__udivsi3": UDIVSI3}
UNREACHED = ("func_080CD8FC", "func_080CD9BC", "func_080CD9D4", "func_080CD9EC", "func_080CDA04",
             "func_080CDBCC", "func_080CDAAC", "func_080CDA4C", "func_080CDCA4")
# value0C is the predicted total of docs/bugs/080C2314: positive is damage, negative is healing.
# func_08133970 gives effect 0x26 (HP healing) and 0x15 (HP damage) mode 1, effect 0x10 mode 0.
A = ((0x10,), -30)                     # effect 0x10, value0C -30
B = ((0x26,), -20)                     # an HP heal: effect 0x26, value0C -20
C = ((0x15,), 40)                      # HP damage: effect 0x15, value0C +40 (the side-1 entries)
H = ((0x26,), -40)                     # an HP heal of 40 (a side-0 entry with one result)
# Mode 0x87's key for a unit above a third of its max HP draws func_08002804 once per entry; side 0 then
# asks func_080C13C8 about context->unit.
CASE7_CALLS = ["func_08002804", "func_08002804", "func_080C13C8"]
_config_symbols = data_symbols


def data_symbols():
    """The harness's symbol table plus agbcc's _call_via_rN thunks and division runtimes."""
    return {**_config_symbols(), **{f"_call_via_r{n}": CALL_VIA + 4 * n for n in range(8)},
            "__modsi3": MODSI3, "__udivsi3": UDIVSI3}


# --- the machine ------------------------------------------------------------------
def allocate(m):
    """func_08007138(owner, size): a fresh zeroed block, 16 free bytes after each."""
    size = m.reg(1)
    address = m.heap_next
    if address + size + 16 > HEAP + HEAP_SIZE:
        sys.exit("the stubbed arena is exhausted")
    m.heap_next = (address + size + 16 + 3) & ~3
    m.uc.mem_write(address, bytes(size))
    m.blocks[address] = size
    m.allocations.append(size)
    m.set_reg(0, address)


def release(m):
    """func_08007170(owner, object)."""
    m.blocks.pop(m.reg(1), None)


def random_value(m):
    m.calls.append("func_08002804")
    m.set_reg(0, 0)


def flagged(m):
    m.calls.append("func_080C13C8")
    m.set_reg(0, 0)


def unreached(name):
    def stub(m):
        m.calls.append(name)
        m.set_reg(0, 0)
    return stub


def node_buffer(m):
    """The 13-slot node buffer (func_08022840(0x34) at 0x080C296A), or None."""
    return next((start for start, length in m.blocks.items() if length == 13 * 4), None)


def guard(uc, access, address, size, value, m):
    """Stops the run at the first write into the arena outside a live block, or past OUT.  With
    m.tolerate, a write into the free word after the node buffer is recorded and the run goes on."""
    if HEAP <= address < HEAP + HEAP_SIZE:
        if any(start <= address and address + size <= start + length for start, length in m.blocks.items()):
            return
        nodes = node_buffer(m)
        if m.tolerate and nodes is not None and nodes + 13 * 4 <= address < nodes + 13 * 4 + 16:
            m.strays.append((uc.reg_read(UC_ARM_REG_PC), address, size, value & 0xFFFFFFFF))
            return
    elif not OUT + GROUP_SIZE <= address < OUT + GROUP_SIZE + 0x1000:
        return
    if m.violation is None:
        m.violation = (uc.reg_read(UC_ARM_REG_PC), address, size, value & 0xFFFFFFFF)
        uc.emu_stop()


def count_guard(uc, access, address, size, value, m):
    """OUT's count is a halfword: a word store there from the function's own code (not the boot
    image's clear in IWRAM) is a copy into out->entries[13], whose owner field is the count."""
    pc = uc.reg_read(UC_ARM_REG_PC)
    if size == 4 and not IWRAM <= pc < IWRAM + 0x8000 and m.overrun is None:
        m.overrun = (pc, m.u16(OUT + GROUP_COUNT), value & 0xFFFFFFFF)
        uc.emu_stop()


def log_walk(uc, address, size, m):
    m.walks.append(uc.reg_read(UC_ARM_REG_R0))


def log_insert(uc, address, size, m):
    m.inserts.append((uc.reg_read(UC_ARM_REG_R1), uc.reg_read(UC_ARM_REG_R2)))


def log_bug2(uc, address, size, m):
    m.tested.append(uc.reg_read(UC_ARM_REG_R0))


def machine(rom):
    m = Machine(rom)
    m.load(CLEAR, rom[CLEAR_IMAGE[0] - ROM_BASE:CLEAR_IMAGE[1] - ROM_BASE])
    m.stub(0x08007138, allocate)
    m.stub(0x08007170, release)
    m.uc.hook_add(UC_HOOK_MEM_WRITE, guard, m, begin=OUT + GROUP_SIZE, end=HEAP + HEAP_SIZE - 1)
    m.uc.hook_add(UC_HOOK_MEM_WRITE, count_guard, m, begin=OUT + GROUP_COUNT, end=OUT + GROUP_COUNT + 3)
    m.uc.hook_add(UC_HOOK_CODE, log_insert, m, begin=INSERT, end=INSERT)
    m.uc.hook_add(UC_HOOK_CODE, log_walk, m, begin=WALK_RETURN, end=WALK_RETURN)
    m.tested = []
    return m


def stubs():
    table = {"func_08002804": random_value, "func_080C13C8": flagged}
    table.update({name: unreached(name) for name in UNREACHED})
    return table


def machines(rom, fixed_obj):
    original = machine(rom)
    for name, behaviour in stubs().items():
        original.stub(address_of(name, {}), behaviour)
    original.uc.hook_add(UC_HOOK_CODE, log_bug2, original, begin=BUG2_SITE, end=BUG2_SITE)
    fixed = machine(rom)
    entry = install_fixed(fixed, fixed_obj, {**stubs(), **NATIVE})
    return (original, ADDRESS), (fixed, entry)


# --- a group and one call ---------------------------------------------------------
def group_base(side):
    return CONTEXT + 0x5C + GROUP_SIZE * (1 if side else 0)


def record(unit):
    return RECORDS + 0x100 * unit


def set_unit(m, unit, hp=100, max_hp=100, stat15=0, stat18=0):
    """A unit and its record: stat 0x13 (HP) at +0x18, 0x14 (max HP) +0x1A, 0x15 +0x1C, 0x18 +0x22."""
    m.uc.mem_write(record(unit), bytes(0x100))
    m.w32(UNITS + 4 * unit, record(unit))
    for selector, value in ((0x13, hp), (0x14, max_hp), (0x15, stat15), (0x18, stat18)):
        m.w16(record(unit) + 0x18 + 2 * (selector - 0x13), value)


def scene(m, side, entries, choices=()):
    """entries: (unit, stat 0x15, stat 0x18, [(effects, value0C), ...]) in group order; choices: the
    object's choice list (+0x5276, its length at +0x527E), which mode 8 draws from."""
    m.uc.mem_write(CONTEXT, bytes(0x5280))
    m.uc.mem_write(OUT, bytes(GROUP_SIZE + 0x1000))
    m.uc.mem_write(HEAP, bytes(HEAP_SIZE))
    m.heap_next, m.blocks, m.allocations = HEAP, {}, []
    m.calls, m.inserts, m.violation = [], [], None
    m.tolerate, m.strays, m.overrun, m.walks = False, [], None, []
    m.tested.clear()
    set_unit(m, SELF)
    m.w32(CONTEXT + 4, UNITS + 4 * SELF)
    group = group_base(side)
    for index, (unit, stat15, stat18, results) in enumerate(entries):
        set_unit(m, unit, stat15=stat15, stat18=stat18)
        base = group + ENTRY_SIZE * index
        m.w32(base, UNITS + 4 * unit)
        for r, (effects, value) in enumerate(results):
            at = base + 4 + RESULT_SIZE * r
            m.w16(at, 1)                                   # action
            for e, effect in enumerate(effects):
                m.w16(at + 4 + 2 * e, effect)
            m.w16(at + 0xA, len(effects))
            m.w16(at + 0xC, value)
        m.w16(base + ENTRY_COUNT, len(results))
    m.w16(group + GROUP_COUNT, len(entries))
    for n, choice in enumerate(choices):
        m.w8(CONTEXT + 0x5276 + n, choice)
    m.w8(CONTEXT + 0x527E, len(choices))


def run(m, entry, mode, side):
    """func_080C2940(CONTEXT, mode, side, OUT); returns whether it returned."""
    sp = STACK_TOP - 0x40
    for k, value in enumerate((CONTEXT, mode, side, OUT)):
        m.set_reg(k, value)
    m.uc.reg_write(UC_ARM_REG_SP, sp)
    m.uc.reg_write(UC_ARM_REG_LR, RETURN | 1)
    m.uc.emu_start(entry | 1, RETURN, count=5_000_000)
    return m.uc.reg_read(UC_ARM_REG_PC) & ~1 == RETURN


def output(m):
    """OUT's entries: (unit, [(effects, value0C, value10), ...])."""
    count = m.u16(OUT + GROUP_COUNT)
    entries = []
    for index in range(min(count, 13)):
        base = OUT + ENTRY_SIZE * index
        unit = (m.u32(base) - UNITS) // 4
        results = []
        for r in range(m.u16(base + ENTRY_COUNT)):
            at = base + 4 + RESULT_SIZE * r
            effects = tuple(m.u16(at + 4 + 2 * e) for e in range(m.u16(at + 0xA)))
            results.append((effects, m.s16(at + 0xC), struct.unpack("<b", m.uc.mem_read(at + 0x10, 1))[0]))
        entries.append((unit, results))
    return count, entries


def keys(m, side, entries):
    """The (unit, key) of each tree insert, in order."""
    group = group_base(side)
    out = []
    for value, key in m.inserts:
        index = (value - group) // ENTRY_SIZE
        out.append((entries[index][0], key))
    return out


def describe(label, m, returned, side, entries):
    count, rows = output(m)
    print(f"   {label} returned={returned} count={count} inserts={keys(m, side, entries)}")
    print(f"   {label} out units {[unit for unit, _ in rows]}")
    if m.violation:
        pc, address, size, value = m.violation
        print(f"   {label} stopped at the first write outside a block: pc {pc:08X} writes {value:#010x} "
              f"({size} bytes) at {address:08X}")
    return count, rows


# --- the cases --------------------------------------------------------------------
def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
          f"[{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    c = Checks()
    (original, rom_entry), (fixed, fixed_entry) = machines(rom, fixed_obj)
    c.check("the ROM's key switch: case 3 (0x080C2B00) calls the insert at 0x080C2B1A and runs on into case 1 "
            "(0x080C2B1E); case 0 branches away (0x080C2AFE)",
            (rom[0x080C2B1A - ROM_BASE:0x080C2B1E - ROM_BASE].hex(), rom[0x080C2B1E - ROM_BASE:0x080C2B20 - ROM_BASE].hex(),
             rom[0x080C2AFE - ROM_BASE:0x080C2B00 - ROM_BASE].hex()),
            ("04f0cbff", "ca20", "aee0"))

    # Bug 1: case 3 of the key switch has no break.
    three = [(1, 40, 7, [C]), (2, 10, 50, [C]), (3, 25, 20, [C])]
    for title, choice, mode in (
            ("1. Trigger: the call at 0x080C077C (mode 8, side 1) draws choice 3: mode 3, stat 0x15,\n"
             "   highest first (func_080C7BC8); three entries", 3, 3),
            ("2. Trigger: the same call draws choice 4: mode 0x83, stat 0x15, lowest first (func_080C7B9C)", 4, 0x83)):
        print(f"\n{title}.")
        results = {}
        for label, m, entry in (("ROM   ", original, rom_entry), ("BUGFIX", fixed, fixed_entry)):
            scene(m, 1, three, [choice])
            returned = run(m, entry, 8, 1)
            results[label] = (returned, m.violation, list(m.inserts), *describe(label, m, returned, 1, three))
            results[label] += (keys(m, 1, three), list(m.calls), list(m.walks), m.overrun)
        rom_r, fix_r = results["ROM   "], results["BUGFIX"]
        c.check("ROM    inserts each entry twice: by stat 0x15 and again by stat 0x18 (the fall-through)",
                rom_r[5], [(1, 40), (1, 7), (2, 10), (2, 50), (3, 25), (3, 20)])
        c.check("BUGFIX inserts each entry once, by stat 0x15", fix_r[5], [(1, 40), (2, 10), (3, 25)])
        c.check("ROM    the tree holds six nodes: the walk returns 6 (r0 at 0x080C3094)", rom_r[7], [6])
        c.check("ROM    returns and lists every entry twice in OUT",
                (rom_r[0], rom_r[3], sorted(Counter(u for u, _ in rom_r[4]).items())),
                (True, 6, [(1, 2), (2, 2), (3, 2)]))
        order = sorted((1, 2, 3), key=lambda u: {1: 40, 2: 10, 3: 25}[u], reverse=not mode & 0x80)
        c.check("BUGFIX returns and lists each entry once, in stat 0x15 order",
                (fix_r[0], fix_r[3], [u for u, _ in fix_r[4]]), (True, 3, order))
        c.check("no write outside a block or over OUT's count and no unexpected callee in either build",
                (rom_r[1], fix_r[1], rom_r[8], fix_r[8], rom_r[6], fix_r[6]), (None, None, None, None, [], []))

    seven = [(u, 10 * u, 100 - u, [C]) for u in range(1, 8)]
    print("\n3. Trigger: the same call, choice 3, seven entries: fourteen tree nodes for a 13-slot node buffer\n"
          "   and a 13-entry OUT.")
    for label, m, entry in (("ROM   ", original, rom_entry), ("BUGFIX", fixed, fixed_entry)):
        scene(m, 1, seven, [3])
        m.tolerate = m is original
        returned = run(m, entry, 8, 1)
        describe(label, m, returned, 1, seven)
        nodes = node_buffer(m)
        if m is original:
            for pc, address, size, value in m.strays:
                print(f"   {label} pc {pc:08X} writes {value:#010x} ({size} bytes) at {address:08X}, the node buffer + "
                      f"{address - nodes:#x}")
            if m.overrun:
                pc, count, value = m.overrun
                print(f"   {label} stopped at pc {pc:08X}: a word store of {value:#010x} at OUT + {GROUP_COUNT:#x} "
                      f"(out->entries[{count}].owner), over OUT's count {count}")
            c.check("ROM    inserts fourteen nodes", len(m.inserts), 14)
            c.check("ROM    the tree holds fourteen nodes: the walk returns 14 (r0 at 0x080C3094)", m.walks, [14])
            c.check("ROM    the node buffer is func_08022840(0x34) (13 slots)", 13 * 4 in m.allocations, True)
            c.check("ROM    func_080C7E68 writes the 14th node pointer one word past the 13-slot buffer",
                    [(WALK_CALLBACK <= pc < WALK_CALLBACK + 0x20, address - nodes) for pc, address, _, _ in m.strays],
                    [(True, 13 * 4)])
            # Highest first, the 14th node is the lowest key of all: unit 1's stat 0x15 (10).
            c.check("ROM    the 14th copy stores entries[13].owner (unit 1) over OUT's count, 13 (0x080C30D2)",
                    m.overrun, (COPY_OWNER_STORE, 13, UNITS + 4 * 1))
            c.check("ROM    does not return, and writes nothing else outside a block", (returned, m.violation),
                    (False, None))
        else:
            c.check("BUGFIX inserts seven nodes, returns, lists each entry once, writes nothing outside a block",
                    (len(m.inserts), returned, m.violation, m.overrun, output(m)[0],
                     sorted(u for u, _ in output(m)[1])), (7, True, None, None, 7, list(range(1, 8))))

    print("\n4. Non-trigger: mode 1 (stat 0x18, case 1 itself), three entries.")
    rows = {}
    for label, m, entry in (("ROM   ", original, rom_entry), ("BUGFIX", fixed, fixed_entry)):
        scene(m, 1, three)
        returned = run(m, entry, 1, 1)
        rows[label] = (returned, keys(m, 1, three), describe(label, m, returned, 1, three))
    c.check("ROM and BUGFIX insert the same keys and return the same OUT", rows["ROM   "], rows["BUGFIX"])
    c.check("each entry once, by stat 0x18", rows["ROM   "][1], [(1, 7), (2, 50), (3, 20)])

    # Bug 2: the side-0 sort tests result I of entry I.
    entry_at = lambda index: group_base(0) + ENTRY_SIZE * index
    def side0(title, entries, unit):
        print(f"\n{title}")
        out = {}
        for label, m, entry in (("ROM   ", original, rom_entry), ("BUGFIX", fixed, fixed_entry)):
            scene(m, 0, entries)
            returned = run(m, entry, 0x87, 0)
            count, rows = describe(label, m, returned, 0, entries)
            results = {u: [(e, v) for e, v, _ in r] for u, r in rows}
            print(f"   {label} unit {unit}'s results {results.get(unit)}, value10 "
                  f"{[f for _, _, f in dict(rows).get(unit, [])]}")
            out[label] = (returned, m.violation, rows, results, list(m.calls), list(m.tested))
        return out["ROM   "], out["BUGFIX"]

    for number, first, second, rom_order, rom_tested, what in (
            (5, A, B, [B, A], "B", "A loses its place: the ROM moves B ahead"),
            (6, B, A, [B, A], "A", "the ROM skips the pair: B stays first")):
        names = {A: "A (effect 0x10, -30)", B: "B (HP heal, -20)"}
        rom_r, fix_r = side0(f"{number}. Trigger: the call at 0x080C078A (mode 0x87, side 0); the entry at group index 1 "
                             f"holds\n   {names[first]} then {names[second]}.",
                             [(1, 0, 0, [H]), (2, 0, 0, [first, second])], 2)
        c.check(f"ROM    tests effect 0x10 on result 1 ({rom_tested}) of the entry (I = 1, 0x080C2D5C: I * 0x33C), "
                f"not result J = 0", rom_r[5], [entry_at(1) + 4 + RESULT_SIZE])
        c.check(f"ROM    {what}", rom_r[3].get(2), rom_order)
        c.check("BUGFIX puts A, the effect-0x10 result, first", fix_r[3].get(2), [A, B])
        c.check("both return, write nothing outside a block, call no unexpected callee",
                (rom_r[0], fix_r[0], rom_r[1], fix_r[1], rom_r[4], fix_r[4]),
                (True, True, None, None, CASE7_CALLS, CASE7_CALLS))

    rom_r, fix_r = side0("7. Non-trigger: B then A in the entry at group index 0, which has two results: result I "
                         "is the only\n   result J.", [(2, 0, 0, [B, A]), (1, 0, 0, [H])], 2)
    c.check("ROM    tests result 0, result J itself", rom_r[5], [entry_at(0) + 4])
    c.check("ROM and BUGFIX return the same OUT", rom_r[2], fix_r[2])
    c.check("both move A ahead of B", (rom_r[3].get(2), fix_r[3].get(2)), ([A, B], [A, B]))
    c.finish()


if __name__ == "__main__":
    main()
