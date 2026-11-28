#!/usr/bin/env python3
"""Behavioural case for func_0801E954: the diagonal neighbour's height is looked up at (column, row + 1).

    python3 docs/bugs/0801E954/repro.py [path/to/baserom.bin]

func_0801E954 places one piece of an object's sprite on the isometric map and
asks func_0801E710 whether the terrain covers it.  Before it asks, it records
the cells around the piece's cell (column, row) = (x >> 5, z >> 5) with their
heights: data_0200F1A0[0..2] = (column - 1, row), (column, row - 1) and the
own cell, and data_0200F1B8[0..2] = (column + 1, row), (column, row + 1) and,
when both of those exist, the diagonal (column + 1, row + 1).  For the
diagonal it stores the right coordinates but takes the height from entry 1's
fields (ldrb r0, [r4, #8]; ldrb r1, [r4, #0xc] at 0x0801EBCC): the height of
(column, row + 1).

This case runs the ORIGINAL function bytes from your ROM and the -DBUGFIX
build of src/**/0801E954.c under a Thumb emulator, with every callee run
from the ROM:
  0. static checks: the faulty lookup and the five correct ones, the reader
     func_0801E710, the OBJ dimension tables, the call chain to the OAM
     builder, and a scan of the ROM for every reference to the functions and
     to data_0200F1A0..data_0200F1D0;
  1. two trigger states: the ROM stores the wrong height, BUGFIX the right
     one, and both return the same result;
  2. three non-trigger states (equal heights, a missing neighbour, the map's
     last column) where the two builds store the same bytes;
  3. a sweep of random states: the stored bytes match a model of each build,
     the results are equal in every state, and the ROM's result does not
     change when every data_0200F1B8 height is overwritten;
  3b. a grid over the cases the argument turns on: every mix of taller and
     lower neighbours, the piece at its cell's corners and centre, the
     footprint owned by each cell around it;
  4. a counterfactual: the exit of func_0801E710 that the high-side test
     guards, reached by planting a state func_0801E954 never builds.
Exits 0 when every assertion holds.

Dependencies
  * Python 3.8+ and unicorn (`pip install unicorn`; tested with 2.1.4).
  * The repository toolchain, as tools/match.py runs it: cpp,
    $HOME/agbcc/gcc/agbcc (override with AGBCC) and arm-none-eabi-as
    (override with CPP / AS).
  * Your ROM: argv[1], default <repo root>/baserom.bin.  No ROM bytes ship
    with this file.  FFTA_ROOT overrides the repository root.
  * FFTA_SWEEP sets the number of random states in section 3 (default 1500).

ROM code that runs unchanged: func_0801C918 (the projection), func_0801CC7C
and func_0801CD4C (does the cell exist), func_0801CC18 (its height),
func_0801E710 with func_0801AD38, func_0801E630 and func_0801E648, the
_call_via_r2 thunk, and the BufferInitializer image that func_08002768
copies to 0x03005E78.  Nothing is stubbed.

Memory the case builds: g_state_02007F40 (layer 0 shown, the base step, the
screen origin), the map header data_02007F10 over a 16 x 16 cell array at
0x02020000, the tile-owner map data_0200D1A0, one piece entry at 0x02030000,
and 0xA5 over data_0200F1A0..data_0200F1D0 so that every byte the function
leaves there is one it wrote.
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
import itertools
import random
from collections import Counter
from types import SimpleNamespace

ADDRESS, EXTENT, FIXED_EXTENT = 0x0801E954, 724, 728
CALL_VIA = 0x08142244                  # agbcc's _call_via_rN = CALL_VIA + 4 * N (bx rN ; nop)
CALLBACKS = 0x0836D4B8                 # g_callbacks_0836D4B8: [0] is the IWRAM BufferInitializer
CLEAR, CLEAR_IMAGE = 0x03005E78, (0x08A38A2C, 0x08A38ADC)   # func_08002768 copies the image there
STATE = 0x02007F40                     # g_state_02007F40: [0] bit 7 hides layer 0 (func_0801E648),
                                       # [2] the base step (func_0801E630), +0x20/+0x22 the screen
                                       # origin (func_0801C918)
MAP = 0x02007F10                       # data_02007F10: +4 the cells, +8 the row stride, +0xA/+0xC the
                                       # first column/row, +0xD/+0xF the columns/rows (func_0801CD4C)
TILES = 0x0200D1A0                     # data_0200D1A0 = func_0801AD38(0): 64 rows x 32 u16 tile owners
NEAR, FAR, FLAG = 0x0200F1A0, 0x0200F1B8, 0x0200F1D0   # data_0200F1A0[3], data_0200F1B8[3], data_0200F1D0
BLOCK = FLAG + 1 - NEAR                # the 0x31 bytes the function writes
CELLS = 0x02020000                     # the case's cell array: 16 x 16 cells of 2 bytes ([0] = height)
STRIDE = 16
PIECE = 0x02030000                     # one piece entry: u32 layout (attr0 | attr1 << 16), u16
C918, CC7C, CC18, E710 = 0x0801C918, 0x0801CC7C, 0x0801CC18, 0x0801E710
NATIVE = {"func_0801C918": C918, "func_0801CC7C": CC7C, "func_0801CC18": CC18,
          "func_0801E710": E710, "_call_via_r2": CALL_VIA + 8}
CALL_SITE = 0x0801EBFE                 # bl func_0801E710, the function's last call
POISON = 0xA5
ROM_SITE = [(0x0801EBC0, 0x2C00, "cmp  r4, #0            ; has_z (has_x tested at 0x0801EBBC)"),
            (0x0801EBC4, 0x4C17, "ldr  r4, =data_0200F1B8"),
            (0x0801EBC6, 0x1C70, "adds r0, r6, #1        ; column + 1"),
            (0x0801EBC8, 0x8220, "strh r0, [r4, #0x10]   ; data_0200F1B8[2].x = column + 1"),
            (0x0801EBCA, 0x82A5, "strh r5, [r4, #0x14]   ; data_0200F1B8[2].z = row + 1"),
            (0x0801EBCC, 0x7A20, "ldrb r0, [r4, #8]      ; data_0200F1B8[1].x: column      <- BUG"),
            (0x0801EBCE, 0x7B21, "ldrb r1, [r4, #0xc]    ; data_0200F1B8[1].z: row + 1     <- BUG"),
            (0x0801EBD8, 0x8260, "strh r0, [r4, #0x12]   ; data_0200F1B8[2].height")]
# The six height lookups: the BL to func_0801CC18 and the two instructions that form its arguments.
LOOKUPS = [(0x0801EAE2, "data_0200F1A0[0] (column - 1, row)",
            (0x0801EADA, 0x0620, "lsls r0, r4, #24  ; r4 = column - 1"),
            (0x0801EADE, 0x0631, "lsls r1, r6, #24  ; r6 = row")),
           (0x0801EB12, "data_0200F1A0[1] (column, row - 1)",
            (0x0801EB0A, 0x0638, "lsls r0, r7, #24  ; r7 = column"),
            (0x0801EB0E, 0x0629, "lsls r1, r5, #24  ; r5 = row - 1")),
           (0x0801EB2C, "data_0200F1A0[2] (column, row)",
            (0x0801EB24, 0x0638, "lsls r0, r7, #24  ; r7 = column"),
            (0x0801EB28, 0x0631, "lsls r1, r6, #24  ; r6 = row")),
           (0x0801EB78, "data_0200F1B8[0] (column + 1, row)",
            (0x0801EB70, 0x0620, "lsls r0, r4, #24  ; r4 = column + 1"),
            (0x0801EB74, 0x0629, "lsls r1, r5, #24  ; r5 = row")),
           (0x0801EBAE, "data_0200F1B8[1] (column, row + 1)",
            (0x0801EBA6, 0x0630, "lsls r0, r6, #24  ; r6 = column"),
            (0x0801EBAA, 0x0629, "lsls r1, r5, #24  ; r5 = row + 1")),
           (0x0801EBD0, "data_0200F1B8[2] (column + 1, row + 1)",
            (0x0801EBCC, 0x7A20, "ldrb r0, [r4, #8]   ; data_0200F1B8[1].x"),
            (0x0801EBCE, 0x7B21, "ldrb r1, [r4, #0xc] ; data_0200F1B8[1].z"))]
# func_0801E710, the only reader of data_0200F1B8.
READER = [(0x0801E856, 0x5E22, "ldrsh r2, [r4, r0]   ; the tile's cell depth (func_0801C918's third output)"),
          (0x0801E85E, 0x428A, "cmp  r2, r1          ; against the piece's depth"),
          (0x0801E860, 0xDB5C, "blt  0x0801E91C      ; a cell behind the piece: next tile"),
          (0x0801E864, 0x42AC, "cmp  r4, r5          ; minimum against the tile's level"),
          (0x0801E866, 0xD259, "bhs  0x0801E91C      ; at or below the piece's level: next tile"),
          (0x0801E870, 0x428A, "cmp  r2, r1"),
          (0x0801E872, 0xD124, "bne  0x0801E8BE      ; equal depth only: the adjacency test"),
          (0x0801E8B4, 0xDA44, "bge  0x0801E940      ; an adjacent low-side cell >= own: result"),
          (0x0801E8C0, 0x4814, "ldr  r0, =data_0200F1A0"),
          (0x0801E8C4, 0x5E42, "ldrsh r2, [r0, r1]   ; own = data_0200F1A0[2].height (r1 = 0x12)"),
          (0x0801E8C6, 0x4914, "ldr  r1, =data_0200F1B8"),
          (0x0801E8CA, 0x5F08, "ldrsh r0, [r1, r4]   ; data_0200F1B8[i].height (r4 = 2)"),
          (0x0801E8CC, 0x4290, "cmp  r0, r2"),
          (0x0801E8CE, 0xDC18, "bgt  0x0801E902      ; taller than own: result + 1"),
          (0x0801E8D4, 0x2B02, "cmp  r3, #2          ; i = 0..2"),
          (0x0801E8F6, 0x4281, "cmp  r1, r0          ; data_0200F1A0[i].height against own"),
          (0x0801E8F8, 0xDC22, "bgt  0x0801E940      ; the low-side exit: result"),
          (0x0801E902, 0x4640, "mov  r0, r8          ; result + 1 (fall-through from 0x0801E900)"),
          (0x0801E904, 0x3001, "adds r0, #1")]
READER_POOL = [(0x0801E910, FLAG), (0x0801E914, NEAR), (0x0801E918, FAR)]
# How func_0801E710's answer reaches the screen.
CHAIN_CALLS = [(0x0801EBFE, E710, "func_0801E954 -> func_0801E710"),
               (0x0801ECF8, ADDRESS, "func_0801EC78 -> func_0801E954, once per piece"),
               (0x0808F50C, 0x0801EC78, "func_0808F414 -> func_0801EC78"),
               (0x0808F650, 0x0808F414, "func_0808F638 -> func_0808F414"),
               (0x0808F65A, CALL_VIA + 4, "func_0808F638 -> slot 0x0839401C (_call_via_r1)"),
               (0x0808F6C8, CALL_VIA + 16, "func_0808F638 -> slot 0x0839402C (_call_via_r4)"),
               (0x08023210, 0x0808F638, "func_080231F4 -> func_0808F638"),
               (0x08023FA8, 0x080069F4, "func_08023F00 (case 2) -> func_080069F4(data_03002710, 9)")]
CHAIN_INSNS = [(0x0808F500, 0x342E, "func_0808F414: adds r4, #0x2e      ; results = object + 0x2E"),
               (0x0808F502, 0x9402, "func_0808F414: str  r4, [sp, #8]   ; func_0801EC78's 7th argument"),
               (0x0808F6B2, 0x301E, "func_0808F638: adds r0, #0x1e      ; object + 0x1E"),
               (0x0808F6B4, 0x9005, "func_0808F638: str  r0, [sp, #0x14] ; the OAM builder's priority array"),
               (0x08023FA6, 0x2109, "func_08023F00: movs r1, #9         ; the list's nine slots")]
CHAIN_WORDS = [(0x0808F670, 0x0839401C), (0x0808F674, 0x0839402C), (CALLBACKS, CLEAR | 1), (0x08023FB4, 0x03002710),
               (0x0839401C, 0x03006171), (0x0839402C, 0x030065A9)]
OVERLAY = [(0x03006170, 0x08A38D24), (0x030065A8, 0x08A3915C)]   # IWRAM copy, ROM image
REFS = {E710: ["BL at 0801EBFE", "BL at 0801EC5A"], 0x0801EC28: ["BL at 0801D758"],
        ADDRESS: ["BL at 0801ECF8"], 0x0801EC78: ["BL at 0808F50C"], 0x0808F414: ["BL at 0808F650"],
        0x0808F638: ["BL at 08023210"],
        0x080231F4: ["word 080231F5 at 08123DF8", "word 080231F5 at 08123F14", "word 080231F5 at 08124020",
                     "word 080231F5 at 08124098", "word 080231F5 at 081241C8", "word 080231F5 at 08124234"]}
RAM_REFS = [(0x0801E910, FLAG), (0x0801E914, NEAR), (0x0801E918, FAR),       # func_0801E710
            (0x0801EC1C, NEAR), (0x0801EC20, FLAG), (0x0801EC24, FAR),       # func_0801E954
            (0x0801EC74, FLAG)]                                              # func_0801EC28
DIMS = [[(8, 8), (16, 16), (32, 32), (64, 64)],          # shape 0, square
        [(16, 8), (32, 8), (32, 16), (64, 32)],          # shape 1, horizontal
        [(8, 16), (8, 32), (16, 32), (32, 64)]]          # shape 2, vertical
OBJ_PIXELS, OBJ_LOG2 = 0x08149964, 0x08149934            # data_08149964[3][4], data_08149934[3][4]
# Paths through func_0801E710: (from, to) instruction pairs.
PATH = (E710, 0x0801E952)
EDGES = {(0x0801E7BE, 0x0801E940): "hidden",   # func_0801E648() == 0: result
         (0x0801E8B4, 0x0801E940): "near",     # equal depth, an adjacent low-side cell >= own: result
         (0x0801E8CE, 0x0801E902): "high",     # a data_0200F1B8 height above own: result + 1
         (0x0801E8D6, 0x0801E8D8): "nohigh",   # no data_0200F1B8 height above own: the low-side loop
         (0x0801E8F8, 0x0801E940): "low",      # the low-side exit: result
         (0x0801E900, 0x0801E902): "fall",     # the low-side loop finds nothing: result + 1
         (0x0801E86E, 0x0801E902): "flag",     # data_0200F1D0 != 0 (func_0801EC28's path)
         (0x0801E93C, 0x0801E940): "none"}     # no tile of the footprint qualifies: result
_config_symbols = data_symbols


def data_symbols():
    """The harness's symbol table plus agbcc's _call_via_rN thunks."""
    return {**_config_symbols(), **{f"_call_via_r{n}": CALL_VIA + 4 * n for n in range(8)}}


# --- the machine ------------------------------------------------------------------
def trace_path(uc, address, size, m):
    edge = EDGES.get((m.prev, address))
    if edge:
        m.edges[edge] += 1
    m.prev = address


def call_site(uc, address, size, m):
    if m.at_call:
        m.at_call(m)


def machine(rom):
    m = Machine(rom)
    m.rom = rom
    m.edges, m.prev, m.at_call = Counter(), 0, None
    m.load(CLEAR, rom[CLEAR_IMAGE[0] - ROM_BASE:CLEAR_IMAGE[1] - ROM_BASE])
    m.uc.hook_add(UC_HOOK_CODE, trace_path, m, begin=PATH[0], end=PATH[1] - 1)
    m.uc.hook_add(UC_HOOK_CODE, call_site, m, begin=CALL_SITE, end=CALL_SITE)
    return m


def machines(rom, fixed_obj):
    original = machine(rom)
    fixed = machine(rom)
    entry = install_fixed(fixed, fixed_obj, NATIVE)
    return (original, ADDRESS), (fixed, entry)


# --- scenes -------------------------------------------------------------------------
def layout(shape, size, x, y):
    """attr0 | attr1 << 16: Y (8 bits) and shape in attr0, X (9 bits) and size in attr1."""
    return (y & 0xFF) | shape << 14 | (x & 0x1FF) << 16 | size << 30


def owner(column, level, row):
    """A tile-owner entry of data_0200D1A0, as func_0801E710 unpacks it (0x0801E820-0x0801E838)."""
    return column | level << 5 | row << 10


def scene(**kw):
    s = SimpleNamespace(heights=[[2] * 16 for _ in range(16)], x0=0, z0=0, w=16, d=16,
                        first=5 * 32 + 16, second=2 * 16, third=6 * 32 + 16, fourth=0, fifth=0,
                        piece=layout(0, 1, -8, -16), flip_x=0, flip_z=0, hidden=0, base=1,
                        ox=128, oy=64, tiles={})
    for k, v in kw.items():
        setattr(s, k, v)
    return s


def footprint(s):
    """The 16 x 8 blocks func_0801E710 scans for the hand-made scenes' piece: 16x16 at (-8, -16), no flips."""
    assert s.piece == layout(0, 1, -8, -16) and not (s.flip_x or s.flip_z or s.fourth or s.fifth)
    x = ((s.first - s.third) >> 1) + s.ox - 8
    z = ((s.first + s.third) >> 2) - (s.second >> 1) + s.oy - 16
    return [(x // 16 + i, z // 8 + j) for i in range(1 + (x % 16 != 0)) for j in range(2 + (z % 8 != 0))]


def owned(s, column, level, row):
    """The scene with every footprint tile owned by (column, row) at level."""
    s.tiles = {b: owner(column, level, row) for b in footprint(s)}
    return s


def cells_bytes(s):
    out = bytearray(STRIDE * 16 * 2)
    for r in range(16):
        for c in range(16):
            out[(r * STRIDE + c) * 2] = s.heights[r][c]
            out[(r * STRIDE + c) * 2 + 1] = (r * 7 + c * 3) & 0xFF   # the second byte: never read here
    return bytes(out)


def tiles_bytes(s):
    out = [0] * (64 * 32)
    for (bx, bz), value in s.tiles.items():
        out[bz * 32 + bx] = value
    return struct.pack("<2048H", *out)


def reset(m, s):
    state = bytearray(0x40)
    state[0], state[2] = s.hidden, s.base
    struct.pack_into("<hh", state, 0x20, s.ox, s.oy)
    m.load(STATE, bytes(state))
    m.load(MAP, struct.pack("<IIHBBBBBB", 0, CELLS, STRIDE, s.x0, 0, s.z0, s.w, 0, s.d))
    m.load(CELLS, cells_bytes(s))
    m.load(TILES, tiles_bytes(s))
    m.load(NEAR, bytes([POISON]) * BLOCK)
    m.load(PIECE, struct.pack("<IH", s.piece, 0))


def run(m, entry, s, at_call=None):
    reset(m, s)
    m.edges.clear()
    m.prev, m.at_call = 0, at_call
    args = [s.first, s.second, s.third, s.fourth, s.fifth, PIECE, s.flip_x, s.flip_z]
    result = m.call(entry, *(a & 0xFFFFFFFF for a in args)) & 0xFF
    m.at_call = None
    return result, bytes(m.uc.mem_read(NEAR, BLOCK)), dict(m.edges)


# --- the model of the neighbour sampling (what the ROM stores, with and without the bug) ---
def present(s, c, r):
    """func_0801CC7C: inside the map's rectangle and a non-zero height byte."""
    c, r = c & 0xFF, r & 0xFF
    if not (s.x0 <= c < s.x0 + s.w and s.z0 <= r < s.z0 + s.d):
        return False
    return s.heights[r][c] != 0


def predict(s, fixed):
    column, row = s.first >> 5, s.third >> 5
    h = lambda c, r: s.heights[r][c]
    near, far = [None] * 3, [None] * 3
    if column - 1 >= 0 and present(s, column - 1, row):
        near[0] = (column - 1, h(column - 1, row), row)
    if row - 1 >= 0 and present(s, column, row - 1):
        near[1] = (column, h(column, row - 1), row - 1)
    near[2] = (column, h(column, row), row)
    has_x = column + 1 <= 15 and present(s, column + 1, row)
    has_z = row + 1 <= 15 and present(s, column, row + 1)
    if has_x:
        far[0] = (column + 1, h(column + 1, row), row)
    if has_z:
        far[1] = (column, h(column, row + 1), row + 1)
    if has_x and has_z:
        far[2] = (column + 1, h(column + 1, row + 1) if fixed else h(column, row + 1), row + 1)
    pack = lambda e: struct.pack("<4h", *e, 0) if e else bytes(8)
    return b"".join(pack(e) for e in near + far) + b"\0"


def entries(block):
    """(x, height, z) of data_0200F1A0[0..2] and data_0200F1B8[0..2]."""
    return [struct.unpack_from("<3h", block, 8 * k) for k in range(6)]


def show(block):
    e = entries(block)
    name = ["near[0]", "near[1]", "own", "far[0]", "far[1]", "far[2]"]
    return "  ".join(f"{name[k]}=({e[k][0]},{e[k][2]}) h{e[k][1]}" for k in range(6)) + f"  flag={block[0x30]}"


def set_far_heights(value):
    def patch(m):
        for k in range(3):
            m.w16(FAR + 8 * k + 2, value)
    return patch


# --- the reference scan -------------------------------------------------------------------
def references(rom, targets):
    """Every way the ROM could reach each target: a Thumb BL at any halfword, a
    Thumb B, B<cond> or ADR within reach, an ARM B/BL at any word, and the
    address (or address | 1) as a 32-bit value at any byte offset, in the 0x08,
    0x0A and 0x0C mirrors."""
    hits = {t: [] for t in targets}
    for found in re.finditer(rb"(?=.[\xf0-\xf7].[\xf8-\xff])", rom, re.DOTALL):
        p = found.start()
        if p & 1:
            continue
        high, low = struct.unpack_from("<HH", rom, p)
        o = ((high & 0x7FF) << 12) | ((low & 0x7FF) << 1)
        target = ROM_BASE + p + 4 + o - ((o & 0x400000) << 1)
        if target in hits:
            hits[target].append(f"BL at {ROM_BASE + p:08X}")
    for t in targets:
        for a in range(t - 2050, t + 2050, 2):
            h, = struct.unpack_from("<H", rom, a - ROM_BASE)
            if h & 0xF800 == 0xE000:
                o = (h & 0x7FF) << 1
                if a + 4 + o - ((o & 0x800) << 1) == t:
                    hits[t].append(f"B at {a:08X}")
            elif h & 0xF000 == 0xD000 and h & 0x0F00 < 0x0E00:
                o = (h & 0xFF) << 1
                if a + 4 + o - ((o & 0x100) << 1) == t:
                    hits[t].append(f"B<cond> at {a:08X}")
            elif h & 0xF800 == 0xA000 and ((a + 4) & ~3) + 4 * (h & 0xFF) == t:
                hits[t].append(f"ADR at {a:08X}")
    arm = re.compile(b"[" + b"".join(b"\\x%02x" % c for c in range(256) if c & 0x0E == 0x0A) + b"]")
    for found in arm.finditer(rom[3::4]):
        p = 4 * found.start()
        o = (struct.unpack_from("<I", rom, p)[0] & 0xFFFFFF) << 2
        target = ROM_BASE + p + 8 + o - ((o & 0x2000000) << 1)
        if target in hits:
            hits[target].append(f"ARM B/BL at {ROM_BASE + p:08X}")
    for t in targets:
        for mirror in (0x08000000, 0x0A000000, 0x0C000000):
            for value in (t - ROM_BASE + mirror, t - ROM_BASE + mirror + 1):
                pattern = struct.pack("<I", value)
                i = rom.find(pattern)
                while i >= 0:
                    hits[t].append(f"word {value:08X} at {ROM_BASE + i:08X}" + ("" if i % 4 == 0 else " (unaligned)"))
                    i = rom.find(pattern, i + 1)
    return hits


def ram_references(rom):
    """Every 32-bit value in [0x0200F1A0, 0x0200F1D4) (the two arrays, data_0200F1D0 and its padding),
    or in any of its EWRAM mirrors (EWRAM repeats every 256 KiB up to 0x02FFFFFF), at any byte offset."""
    mirrors = b"".join(b"\\x%02x" % (k << 2) for k in range(64))
    pattern = re.compile(rb"(?=[\xa0-\xd3]\xf1[" + mirrors + rb"]\x02)", re.DOTALL)
    return [(ROM_BASE + f.start(), struct.unpack_from("<I", rom, f.start())[0]) for f in pattern.finditer(rom)]


def bl_target(rom, site):
    high, low = struct.unpack_from("<HH", rom, site - ROM_BASE)
    o = ((high & 0x7FF) << 12) | ((low & 0x7FF) << 1)
    return site + 4 + o - ((o & 0x400000) << 1)


def halfword(rom, a):
    return struct.unpack_from("<H", rom, a - ROM_BASE)[0]


def word(rom, a):
    return struct.unpack_from("<I", rom, a - ROM_BASE)[0]


# --- the sweep ------------------------------------------------------------------------------
def random_scene(rng):
    w = 16 if rng.random() < 0.75 else rng.randint(4, 16)
    d = 16 if rng.random() < 0.75 else rng.randint(4, 16)
    x0, z0 = rng.randint(0, 16 - w), rng.randint(0, 16 - d)
    heights = [[0 if rng.random() < 0.12 else rng.randint(1, 10) for _ in range(16)] for _ in range(16)]
    column, row = rng.randint(x0, x0 + w - 1), rng.randint(z0, z0 + d - 1)
    if heights[row][column] == 0:
        heights[row][column] = rng.randint(1, 10)          # the piece's own cell has a floor
    if rng.random() < 0.2:
        dx = dz = 0                                        # the cell's corner: equal depths
    else:
        dx, dz = (rng.choice([0, 16, 16, 31, rng.randint(0, 31)]) for _ in range(2))
    first, third = column * 32 + dx, row * 32 + dz
    second = max(0, heights[row][column] * 16 + rng.randint(-4, 12))
    ox, oy = 256 + rng.randint(-32, 32), 128 + rng.randint(-32, 32)
    sx = ((first - third) >> 1) + ox
    sz = ((first + third) >> 2) - (second >> 1) + oy
    tiles = {}
    for bz in range(max(0, (sz - 96) >> 3), min(63, (sz + 96) >> 3) + 1):
        for bx in range(max(0, (sx - 96) >> 4), min(31, (sx + 96) >> 4) + 1):
            if rng.random() < 0.3:
                continue
            c = min(31, max(0, column + rng.randint(-2, 2)))
            r = min(31, max(0, row + rng.randint(-2, 2)))
            tiles[(bx, bz)] = owner(c, rng.randint(0, 12), r)
    return scene(heights=heights, x0=x0, z0=z0, w=w, d=d, first=first, second=second, third=third,
                 fourth=rng.randint(-16, 16), fifth=rng.randint(-16, 16),
                 piece=layout(rng.randint(0, 2), rng.randint(0, 3), rng.randint(-32, 31), rng.randint(-48, 15)),
                 flip_x=rng.randint(0, 1), flip_z=rng.randint(0, 1),
                 hidden=0x80 if rng.random() < 0.03 else 0, base=rng.randint(0, 2), ox=ox, oy=oy, tiles=tiles)


# --- the sections ---------------------------------------------------------------------------
def section0(c, rom):
    print("\n0. Static checks")
    for a, want, text in ROM_SITE:
        c.check(f"{a:08X} {text}", f"{halfword(rom, a):04X}", f"{want:04X}")
    for bl, name, *insns in LOOKUPS:
        c.check(f"{bl:08X} bl func_0801CC18 for {name}", f"{bl_target(rom, bl):08X}", f"{CC18:08X}")
        for a, want, text in insns:
            c.check(f"  {a:08X} {text}", f"{halfword(rom, a):04X}", f"{want:04X}")
    for a, want, text in READER:
        c.check(f"func_0801E710 {a:08X} {text}", f"{halfword(rom, a):04X}", f"{want:04X}")
    for a, want in READER_POOL:
        c.check(f"func_0801E710 pool {a:08X}", f"{word(rom, a):08X}", f"{want:08X}")
    words = ram_references(rom)
    c.check("every aligned ROM word in [0x0200F1A0, 0x0200F1D4) or an EWRAM mirror of it",
            [(f"{a:08X}", f"{v:08X}") for a, v in words if a % 4 == 0],
            [(f"{a:08X}", f"{v:08X}") for a, v in RAM_REFS])
    print("  unaligned matches (not literal words): "
          + ", ".join(f"{v:08X} at {a:08X}" for a, v in words if a % 4))
    for shape in range(3):
        for size in range(4):
            k = (shape * 4 + size) * 4
            px = tuple(rom[OBJ_PIXELS - ROM_BASE + k:][:2])
            lg = tuple(rom[OBJ_LOG2 - ROM_BASE + k:][:2])
            w, h = DIMS[shape][size]
            c.check(f"OBJ shape {shape} size {size}: data_08149964 (pixels), data_08149934 (log2 tiles)",
                    (px, lg), ((w, h), ((w // 8).bit_length() - 1, (h // 8).bit_length() - 1)))
    for site, target, text in CHAIN_CALLS:
        c.check(f"{site:08X} {text}", f"{bl_target(rom, site):08X}", f"{target:08X}")
    for a, want, text in CHAIN_INSNS:
        c.check(f"{a:08X} {text}", f"{halfword(rom, a):04X}", f"{want:04X}")
    for a, want in CHAIN_WORDS:
        c.check(f"word at {a:08X}", f"{word(rom, a):08X}", f"{want:08X}")
    for iwram, image in OVERLAY:
        c.check(f"IWRAM {iwram:08X} is the image's {image:08X} (same offset as {CLEAR:08X} / {CLEAR_IMAGE[0]:08X})",
                iwram - CLEAR, image - CLEAR_IMAGE[0])
    hits = references(rom, list(REFS))
    for t, want in REFS.items():
        c.check(f"references to {t:08X}", hits[t], want)


def compare(c, label, rom_run, fixed_run, s, same_path=True):
    (r0, b0, e0), (r1, b1, e1) = rom_run, fixed_run
    print(f"  {label}")
    print(f"    ROM:    result {r0}  {show(b0)}\n            path {sorted(e0)}")
    print(f"    BUGFIX: result {r1}  {show(b1)}\n            path {sorted(e1)}")
    c.check("ROM: every byte of [0x0200F1A0, 0x0200F1D1) is what the model of the ROM predicts",
            b0 == predict(s, False), True)
    c.check("BUGFIX: every byte is what the model of the fix predicts", b1 == predict(s, True), True)
    c.check("same result", r0, r1)
    if same_path:
        c.check("same path through func_0801E710", sorted(e0), sorted(e1))


def section1(c, original, fixed):
    print("\n1. Trigger: both high-side neighbours present, the diagonal's height differs from (column, row + 1)'s")
    # The piece stands at the centre of cell (5, 6), level 2; the footprint's four tiles belong to the
    # diagonal cell (6, 7), at level 4.
    for tag, h57, h67 in (("a", 1, 6), ("b", 5, 1)):
        heights = [[2] * 16 for _ in range(16)]
        heights[6][5], heights[6][6], heights[7][5], heights[7][6] = 2, 2, h57, h67
        heights[6][4], heights[5][5] = 3, 2
        s = owned(scene(heights=heights), 6, 4, 7)
        c.check(f"({tag}) the footprint", s.tiles and sorted(s.tiles), [(6, 16), (6, 17), (7, 16), (7, 17)])
        ro, fx = run(*original, s), run(*fixed, s)
        print(f"\n  ({tag}) own (5,6) h2, (6,6) h2, (5,7) h{h57}, diagonal (6,7) h{h67}; the piece at world "
              f"({s.first}, {s.second}, {s.third}), 16x16, the footprint owned by (6,7) at level 4")
        compare(c, "func_0801E954", ro, fx, s, same_path=False)
        c.check("ROM: data_0200F1B8[2].height is (5, 7)'s", entries(ro[1])[5][1], h57)
        c.check("BUGFIX: data_0200F1B8[2].height is the diagonal (6, 7)'s", entries(fx[1])[5][1], h67)
        c.check("data_0200F1B8[2].x, .z = (6, 7) in both", (entries(ro[1])[5][0], entries(ro[1])[5][2],
                entries(fx[1])[5][0], entries(fx[1])[5][2]), (6, 7, 6, 7))
        c.check("every other byte of [0x0200F1A0, 0x0200F1D1) is the same",
                ro[1][:0x2A] + ro[1][0x2C:] == fx[1][:0x2A] + fx[1][0x2C:], True)
        if tag == "a":
            c.check("ROM: no high-side height above own, so the low-side loop runs and falls through",
                    sorted(ro[2]), ["fall", "nohigh"])
            c.check("BUGFIX: the diagonal is above own", sorted(fx[2]), ["high"])
            c.check("both answer result + 1 (base 1 + 1)", (ro[0], fx[0]), (2, 2))
        else:
            c.check("both: (5, 7) is above own, the same exit", (sorted(ro[2]), sorted(fx[2])), (["high"], ["high"]))


def section2(c, original, fixed):
    print("\n2. Non-trigger states: the two builds store the same bytes and return the same result")
    base = [[2] * 16 for _ in range(16)]
    cases = []
    h = [row[:] for row in base]
    h[7][5], h[7][6] = 3, 3
    cases.append(("(c) the diagonal (6, 7) and (5, 7) both h3", owned(scene(heights=h), 6, 4, 7)))
    h = [row[:] for row in base]
    h[6][6], h[7][6] = 0, 6
    cases.append(("(d) (6, 6) has no floor: entry 0 and entry 2 are not written", owned(scene(heights=h), 6, 4, 7)))
    h = [row[:] for row in base]
    h[7][15] = 6
    cases.append(("(e) the piece in column 15, the map's last: entry 0 and entry 2 are not written",
                  owned(scene(heights=h, first=15 * 32 + 16, ox=0), 15, 4, 7)))
    for label, s in cases:
        ro, fx = run(*original, s), run(*fixed, s)
        compare(c, label, ro, fx, s)
        c.check("identical bytes", ro[1] == fx[1], True)
    return cases


def section3(c, original, fixed, count, seed=0x0801E954):
    print(f"\n3. Sweep: {count} random states (seed {seed:#x}): map heights, the piece's position, layout and flips,"
          " the tile owners")
    rng = random.Random(seed)
    stats = Counter()
    paths = {"ROM": Counter(), "BUGFIX": Counter()}
    bad = []
    for n in range(count):
        s = random_scene(rng)
        ro, fx = run(*original, s), run(*fixed, s)
        k0, k1 = run(*original, s, set_far_heights(0)), run(*original, s, set_far_heights(0x7FFF))
        paths["ROM"].update(ro[2])
        paths["BUGFIX"].update(fx[2])
        differs = ro[1] != fx[1]
        stats["differ"] += differs
        stats["rom_model"] += ro[1] == predict(s, False)
        stats["fixed_model"] += fx[1] == predict(s, True)
        stats["same_result"] += ro[0] == fx[0]
        stats["knockout"] += ro[0] == k0[0] == k1[0]
        stats["flipped"] += "nohigh" in ro[2] and "high" in fx[2]
        stats["flipped_back"] += "high" in ro[2] and "nohigh" in fx[2]
        if ro[0] != fx[0] and len(bad) < 3:
            bad.append(s)
    for name in paths:
        print(f"  {name:6} paths: " + ", ".join(f"{k} {paths[name][k]}" for k in sorted(EDGES.values())))
    c.check("ROM bytes = the model of the ROM, every state", stats["rom_model"], count)
    c.check("BUGFIX bytes = the model of the fix, every state", stats["fixed_model"], count)
    print(f"  states where the stored data_0200F1B8[2].height differs: {stats['differ']}")
    c.check("the bug changes the stored height in some states", stats["differ"] > count // 10, True)
    print(f"  states where only the diagonal is above own (ROM: low-side loop, BUGFIX: high exit): {stats['flipped']}"
          f"; the reverse: {stats['flipped_back']}")
    c.check("the changed height changes the path in some states", stats["flipped"] > 0, True)
    c.check("same result in every state", stats["same_result"], count)
    c.check("ROM result unchanged with every data_0200F1B8 height forced to 0, and to 0x7FFF, at 0x0801EBFE",
            stats["knockout"], count)
    c.check("the low-side exit (0x0801E8F8 -> 0x0801E940) is never taken", paths["ROM"]["low"] + paths["BUGFIX"]["low"], 0)
    for edge in ("near", "high", "nohigh", "fall", "none", "hidden"):
        c.check(f"the sweep reaches '{edge}' in both builds", paths["ROM"][edge] > 0 and paths["BUGFIX"][edge] > 0, True)
    c.check("data_0200F1D0 is 0 at the test in every run ('flag' never)", paths["ROM"]["flag"] + paths["BUGFIX"]["flag"], 0)


def section3b(c, original, fixed):
    print("\n3b. Grid: own (5, 6) h2; (4, 6), (5, 5), (6, 6), (5, 7) and the diagonal (6, 7) each h1 or h3;")
    print("    the piece at five positions in its cell (corners give equal depths); the footprint owned by")
    print("    each cell of the 3 x 3 block around it, at level 5 (above the piece's level 2)")
    cells = [(4, 6), (5, 5), (6, 6), (5, 7), (6, 7)]
    positions = [(0, 0), (0, 31), (31, 0), (16, 16), (31, 31)]
    owners = [(5 + i, 6 + j) for j in (-1, 0, 1) for i in (-1, 0, 1)]
    paths = {"ROM": Counter(), "BUGFIX": Counter()}
    stats = Counter()
    for bits in itertools.product((1, 3), repeat=5):
        heights = [[2] * 16 for _ in range(16)]
        for (cx, cz), hh in zip(cells, bits):
            heights[cz][cx] = hh
        for dx, dz in positions:
            for ox_, oz_ in owners:
                s = owned(scene(heights=heights, first=5 * 32 + dx, third=6 * 32 + dz), ox_, 5, oz_)
                ro, fx = run(*original, s), run(*fixed, s)
                paths["ROM"].update(ro[2])
                paths["BUGFIX"].update(fx[2])
                stats["n"] += 1
                stats["models"] += ro[1] == predict(s, False) and fx[1] == predict(s, True)
                stats["same"] += ro[0] == fx[0]
                stats["differ"] += ro[1] != fx[1]
                stats["flipped"] += "nohigh" in ro[2] and "high" in fx[2]
    for name in paths:
        print(f"  {name:6} paths: " + ", ".join(f"{k} {paths[name][k]}" for k in sorted(EDGES.values())))
    n = stats["n"]
    print(f"  {n} states; the stored height differs in {stats['differ']}, the path in {stats['flipped']}")
    c.check("both builds store what their models predict, every state", stats["models"], n)
    c.check("the stored height differs exactly when (5, 7) and (6, 7) differ: half the states", stats["differ"], n // 2)
    c.check("same result in every state", stats["same"], n)
    c.check("the low-side exit is never taken", paths["ROM"]["low"] + paths["BUGFIX"]["low"], 0)
    c.check("the equal-depth exit ('near') is reached", paths["ROM"]["near"] > 0, True)


def section4(c, original):
    print("\n4. Counterfactual: what the high-side test guards.  The low-side exit needs a footprint tile owned")
    print("   by a low-side entry taller than the own cell and deeper than the piece.  The low-side entries")
    print("   func_0801E954 stores are never deeper than the piece, and at equal depth the adjacency test")
    print("   answers first.  Plant data_0200F1A0[0] = (6, 7) h4 at 0x0801EBFE, a state it never builds:")
    heights = [[2] * 16 for _ in range(16)]
    heights[7][5], heights[7][6] = 1, 6
    s = owned(scene(heights=heights), 6, 4, 7)

    def plant(diagonal):
        def patch(m):
            m.uc.mem_write(NEAR, struct.pack("<4h", 6, 4, 7, 0))
            m.w16(FAR + 0x12, diagonal)
        return patch
    for label, diagonal, want, path in (("data_0200F1B8[2].height 1 (the ROM's value)", 1, 1, ["low", "nohigh"]),
                                        ("data_0200F1B8[2].height 6 (the fixed value)", 6, 2, ["high"])):
        r, _, e = run(*original, s, plant(diagonal))
        print(f"  {label}: result {r}, path {sorted(e)}")
        c.check("  result", r, want)
        c.check("  path", sorted(e), path)


def main():
    rom = load_rom()
    source, fixed_obj = build_pair(rom, ADDRESS, EXTENT)
    print(f"source {source.relative_to(ROOT)}: default build == ROM bytes [{ADDRESS:08X}, {ADDRESS + EXTENT:08X})")
    c = Checks()
    text, _, functions = fixed_obj
    c.check("the -DBUGFIX build's size", functions[f"func_{ADDRESS:08X}"][1], FIXED_EXTENT)
    section0(c, rom)
    original, fixed = machines(rom, fixed_obj)
    section1(c, original, fixed)
    section2(c, original, fixed)
    section3(c, original, fixed, int(os.environ.get("FFTA_SWEEP", "1500")))
    section3b(c, original, fixed)
    section4(c, original)
    c.finish()


if __name__ == "__main__":
    main()
