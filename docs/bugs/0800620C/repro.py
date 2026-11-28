#!/usr/bin/env python3
"""Behavioural case for func_0800620C: a 64x64 text map never completes.

    python3 docs/bugs/0800620C/repro.py [path/to/baserom.bin]

The function is unreachable in FFTA (see README.md): this case runs the
ORIGINAL function bytes from your ROM and the -DBUGFIX build of
src/**/0800620C.c under a Thumb emulator as the task scheduler would, one call
per frame, on the same task.  For an entry of kind 3 (a 64x64 text map) both
queue the four 32x32 quadrants on frames 1-4.  The ROM then never sets `done`:
the task stays in state 0x101, queues a 32-row transfer from address 0 to
address 0 on every later frame, never loads the next entry and never reaches
state 2, which func_08005BB0 (run from the ROM) tests as "finished".  The
BUGFIX build loads the next entry on frame 5 and finishes on frame 6.  Two
non-trigger lists (32x64 + 64x32 maps; one 32x32 map) give identical frames.
Exits 0 when every assertion holds.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.

ROM code that runs unchanged: memcpy (0x081443FC, the entry copy),
func_08000BAC (queues a row-by-row transfer request at data_03002BCC),
func_08005BB0 (the "task finished" test), _call_via_r2 and the shape table
data_0836D498.  After each frame the case plays the VBlank consumer
func_080007C8: it records every queued request and empties the queue, as
that function does once it has run them.

Stubs (each entry is replaced by `bx lr` plus a Python behaviour):
  * func_08005B28 (task-heap allocator): bump blocks, pre-filled with 0xEE.
  * func_08005B40 (free): logged.
  * g_callbacks_0836D4B8[0] (IWRAM 0x03005E78): zero-fills (dst, size).
  * func_08005FC4 (tile decoder) and func_08000A98 (linear transfer, affine
    maps): logged; the entries used here are plain fills of text maps, so
    neither is reached.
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
ADDRESS, EXTENT = 0x0800620C, 1086
FILL = 0x03005E78                          # g_callbacks_0836D4B8[0]
QUEUE = 0x03002BCC                         # data_03002BCC: head of the transfer requests
MEMCPY, QUEUE_ROWS, FINISHED = 0x081443FC, 0x08000BAC, 0x08005BB0
TASK = EWRAM + 0x4000                      # Task: state at +0x14, payload (TilePayload) at +0x18
PAYLOAD = TASK + 0x18
EVENT = EWRAM + 0x3F00                     # the scheduler's TaskEvent (phase first)
ENTRIES = EWRAM + 0x5000                   # the caller's TileEntry list (16 bytes each)
HEAP = EWRAM + 0x20000
FRAMES = 12
# agbcc's call thunks, bx rN at 0x08142244 + 4N, for the callback call
THUNKS = {f"_call_via_r{n}": 0x08142244 + 4 * n for n in range(8)}
_config_symbols = data_symbols


def data_symbols():
    """The harness's symbol table plus the runtime names, which carry no address."""
    return {**_config_symbols(), **THUNKS, "memcpy": MEMCPY}


STUBS = {"func_08005FC4": lambda m: m.log.append("func_08005FC4"),
         "func_08000A98": lambda m: m.log.append("func_08000A98"),
         "func_08005B40": lambda m: m.log.append(("free", hex(m.reg(0))))}


def prepare(m):
    m.heap, m.log = HEAP, []
    m.uc.mem_write(HEAP, b"\xEE" * 0x8000)

    def alloc(m):
        size = m.reg(0)
        block = m.heap
        m.heap = (block + size + 3) & ~3
        m.log.append(("alloc", size))
        m.set_reg(0, block)

    m.stub(FILL, lambda m: m.uc.mem_write(m.reg(0), bytes(m.reg(1))))
    m.stub(0x08005B28, alloc)


def machines(rom, fixed_obj):
    original = Machine(rom)
    prepare(original)
    for name, behaviour in STUBS.items():
        original.stub(address_of(name, {}), behaviour)
    fixed = Machine(rom)
    prepare(fixed)
    used = {name for _, _, name, _ in fixed_obj[1]}
    entry = install_fixed(fixed, fixed_obj, {
        **STUBS, "func_08005B28": 0x08005B28, "func_08000BAC": QUEUE_ROWS, "memcpy": MEMCPY,
        **{n: a for n, a in THUNKS.items() if n in used}})
    return (original, ADDRESS), (fixed, entry)


def entry(fill, destination, kind):
    """A plain-fill TileEntry: image.fill, destination, kind, palette, tile_offset."""
    return struct.pack("<H6xIBBH", fill, destination, kind, 0, 0)


def run(m, function, entries):
    """Spawns the task as func_08005954 does, then runs it as func_08005A24
    does, one call per frame, for FRAMES frames or until it reports state 2."""
    m.uc.mem_write(TASK, bytes(0x18 + 0x40 + 16 * len(entries)))
    m.uc.mem_write(ENTRIES, b"".join(entries))
    m.w32(QUEUE, 0)
    m.log = []
    # the spawn: a copy of the descriptor, phase 0 (items at +4, count at +0x14)
    m.uc.mem_write(EVENT, bytes(0x1C))
    m.w32(EVENT + 4, ENTRIES)
    m.w16(EVENT + 0x14, len(entries))
    m.call(function, TASK, EVENT, PAYLOAD)
    m.w16(TASK + 0x14, 0x100)
    frames = []
    for frame in range(1, FRAMES + 1):
        m.uc.mem_write(EVENT, bytes(0x1C))
        m.w16(EVENT, m.u16(TASK + 0x14))
        m.call(function, TASK, EVENT, PAYLOAD)
        m.w16(TASK + 0x14, m.u16(EVENT))
        requests, node = [], m.u32(QUEUE)
        while node:                       # the VBlank consumer runs and drops every request
            requests.append(tuple(map(hex, (m.u32(node + 4), m.u32(node + 8), m.u32(node + 12),
                                            m.u16(node + 0x10), m.u16(node + 0x12), m.u16(node + 0x14)))))
            node = m.u32(node + 0x18)
        m.w32(QUEUE, 0)
        state = m.u16(TASK + 0x14)
        finished = m.call(FINISHED, TASK)
        frames.append({"frame": frame, "state": hex(state), "current": m.u16(PAYLOAD + 2),
                       "requests": requests, "finished": finished})
        if state == 2:
            break
    return frames


def quadrants(buffer, destination, width):
    """The 32x32 blocks a text map of `width` tiles is sent in, as
    (source, destination, control, rows, source step, destination step)."""
    return tuple(map(hex, (buffer, destination, 0x80000020, 0x20, width * 2, 0x40)))


def show(label, frames):
    for f in frames:
        req = ", ".join(f"{int(s, 16):#010x}->{int(d, 16):#010x}" for s, d, *_ in f["requests"]) or "-"
        print(f"   {label} frame {f['frame']:2}: state {f['state']:>5}, entry {f['current']}, "
              f"finished {f['finished']}, queued {req}")


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes "
          f"[{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    shapes = [struct.unpack_from("<BBH", rom, 0x36D498 + 4 * k) for k in range(8)]
    c = Checks()
    c.check("data_0836D498 row 3 (text, size 3): 64 x 64 tiles, 0x2000 bytes", shapes[3], (64, 64, 0x2000))

    print("\n1. Trigger: a 64x64 text map (kind 0x43) followed by a 32x32 one (kind 0x40).")
    (original, rom_entry), (fixed, fixed_entry) = machines(rom, fixed_obj)
    entries = [entry(0x0123, 0x06008000, 0x43), entry(0x0456, 0x0600E000, 0x40)]
    rom_frames = run(original, rom_entry, entries)
    fixed_frames = run(fixed, fixed_entry, entries)
    show("ROM   ", rom_frames)
    show("BUGFIX", fixed_frames)
    big = HEAP                                # first block from each machine's allocator
    four = [quadrants(big + s, 0x06008000 + d, 64) for s, d in
            ((0, 0), (0x40, 0x800), (0x1000, 0x1000), (0x1040, 0x1800))]
    c.check("ROM    frames 1-4 queue the four quadrants",
            [f["requests"] for f in rom_frames[:4]], [[q] for q in four])
    c.check("BUGFIX frames 1-4 queue the four quadrants",
            [f["requests"] for f in fixed_frames[:4]], [[q] for q in four])
    c.check("ROM    map buffer holds the fill", (original.u16(big), original.u16(big + 0x1FFE)), (0x0123, 0x0123))
    c.check(f"ROM    still state 0x101 on entry 0 after {FRAMES} frames, never finished",
            (len(rom_frames), rom_frames[-1]["state"], rom_frames[-1]["current"],
             any(f["finished"] for f in rom_frames)), (FRAMES, "0x101", 0, False))
    c.check("ROM    progress counter keeps counting (payload->progress.consumed)",
            original.u16(PAYLOAD + 0x10), FRAMES)
    c.check(f"ROM    frames 5-{FRAMES} each queue 32 rows from 0x00000000 to 0x00000000",
            {tuple(f["requests"]) for f in rom_frames[4:]}, {(quadrants(0, 0, 64),)})
    c.check("ROM    the second entry (0x0600E000) is never loaded",
            any(r[1] == hex(0x0600E000) for f in rom_frames for r in f["requests"]), False)
    c.check("ROM    allocations and frees: the 0x2000-byte buffer stays allocated",
            original.log, [("alloc", 0x2000)])
    small = HEAP + 0x2000
    c.check("BUGFIX frame 5 loads the second entry (32x32)",
            (fixed_frames[4]["requests"], fixed_frames[4]["current"]),
            ([quadrants(small, 0x0600E000, 32)], 2))
    c.check("BUGFIX frame 6: state 2, func_08005BB0 reports finished",
            (len(fixed_frames), fixed_frames[-1]["state"], fixed_frames[-1]["finished"]), (6, "0x2", 1))
    c.check("BUGFIX allocations and frees", fixed.log,
            [("alloc", 0x2000), ("free", hex(big)), ("alloc", 0x800)])

    cases = [("2. Non-trigger: a 32x64 map (kind 0x42) then a 64x32 map (kind 0x41)",
              [entry(0x0111, 0x06008000, 0x42), entry(0x0222, 0x0600C000, 0x41)]),
             ("3. Non-trigger: one 32x32 map (kind 0x40)", [entry(0x0333, 0x0600F800, 0x40)])]
    for title, entries in cases:
        print(f"\n{title}.")
        (original, rom_entry), (fixed, fixed_entry) = machines(rom, fixed_obj)
        rom_frames = run(original, rom_entry, entries)
        fixed_frames = run(fixed, fixed_entry, entries)
        show("ROM   ", rom_frames)
        c.check("ROM and BUGFIX: identical frames, requests and states", rom_frames, fixed_frames)
        c.check("both finish (state 2) within the run", rom_frames[-1]["finished"], 1)
        c.check("identical allocations and frees", original.log, fixed.log)
        c.check("no request from address 0",
                any(r[0] == "0x0" for f in rom_frames for r in f["requests"]), False)
    c.finish()


if __name__ == "__main__":
    main()
