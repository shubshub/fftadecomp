# func_0801E954: the diagonal neighbour's height is looked up at (column, row + 1)

**Status: reachable in ordinary play; no visible effect.**
* The wrong height is stored whenever a sprite piece stands on a cell whose
  two front neighbours both exist and whose diagonal neighbour has a
  different height from (column, row + 1).
* The only reader is `func_0801E710`. Its answer cannot depend on that
  height, or on any other height in `data_0200F1B8` (see "Impact").
* `repro.py` runs the ROM's own bytes and the BUGFIX build. They store
  different heights, sometimes take different paths through
  `func_0801E710`, and return the same result in every state tried.
  That is 1,500 random states, a grid of 1,440 corner cases, and five
  hand-made states.

## The bug

`func_0801E954(first, second, third, fourth, fifth, data, flip_x, flip_z)`
places one piece of an object's sprite. (first, second, third) is the
object's world position (x, y, z), (fourth, fifth) an extra offset, and
`data` the piece's OAM attribute pair. It asks
`func_0801E710` whether the terrain covers the piece. First it records the
cells around the piece's cell, (column, row) = (x >> 5, z >> 5), with their
heights from `func_0801CC18`. Each entry is `{s16 x, s16 height, s16 z, s16}`
(8 bytes):

| entry | cell | stored when |
|---|---|---|
| `data_0200F1A0[0]` | (column - 1, row) | column - 1 >= 0 and the cell exists |
| `data_0200F1A0[1]` | (column, row - 1) | row - 1 >= 0 and the cell exists |
| `data_0200F1A0[2]` | (column, row), the own cell | always |
| `data_0200F1B8[0]` | (column + 1, row) | column + 1 <= 15 and the cell exists (`has_x`) |
| `data_0200F1B8[1]` | (column, row + 1) | row + 1 <= 15 and the cell exists (`has_z`) |
| `data_0200F1B8[2]` | (column + 1, row + 1), the diagonal | `has_x && has_z` |

"Exists" means `func_0801CC7C`: the cell lies inside the map rectangle and
its height byte is not 0. Both arrays are cleared first through
`g_callbacks_0836D4B8[0]`, the IWRAM BufferInitializer. So an entry that is
not stored reads (0, 0) with height 0.

Five of the six lookups pass the coordinates they have just stored, from
the registers that hold them (r4/r6, r7/r5, r7/r6, r4/r5 and r6/r5, before
the BLs at 0x0801EAE2, 0x0801EB12, 0x0801EB2C, 0x0801EB78 and 0x0801EBAE).
The diagonal's lookup does not:

```
0801EBC4  ldr  r4, =data_0200F1B8
0801EBC6  adds r0, r6, #1          ; column + 1
0801EBC8  strh r0, [r4, #0x10]     ; data_0200F1B8[2].x = column + 1
0801EBCA  strh r5, [r4, #0x14]     ; data_0200F1B8[2].z = row + 1
0801EBCC  ldrb r0, [r4, #8]        ; data_0200F1B8[1].x = column      <- BUG
0801EBCE  ldrb r1, [r4, #0xc]      ; data_0200F1B8[1].z = row + 1     <- BUG
0801EBD0  bl   func_0801CC18
0801EBD8  strh r0, [r4, #0x12]     ; data_0200F1B8[2].height
```

Entry 2 gets the right coordinates but the height of entry 1's cell,
(column, row + 1).

## Trigger and reachability

The trigger has three conditions:
* `has_x` and `has_z` both hold: (column + 1, row) and (column, row + 1)
  exist, and column, row <= 14;
* the piece's own cell is on the map;
* height(column + 1, row + 1) != height(column, row + 1).

Any cell whose two front neighbours exist and whose diagonal has a
different height from (column, row + 1) meets them. On uneven terrain that
is an ordinary cell. This case does not measure how often it happens in
FFTA's maps. The random maps of section 3 trigger it in 882 of 1,500
states, but that says something about those maps, not the game's.

How the function is reached. `repro.py` scans the ROM for every BL, B,
B<cond>, ADR, ARM B/BL and 32-bit word that could reach each function, in
the 0x08, 0x0A and 0x0C mirrors. Each function in the chain has one
caller:

| function | what it does | reached from |
|---|---|---|
| `func_0801E954` | one piece | BL at 0x0801ECF8 in `func_0801EC78` |
| `func_0801EC78` | `results[i] = func_0801E954(..., &list->entries[i], ...)` for each piece of an object | BL at 0x0808F50C in `func_0808F414` |
| `func_0808F414` | walks the render tree. It recomputes an object's results when the object's piece list changed (+0x158 against +0x154), or when its flags (+0) do not mark it done. Done means bit 0 set and bit 5 clear; an object with bit 1 clear is also recomputed while fewer than two have been in this walk (0x0808F46A-0x0808F49C). A recompute sets bits 0 and 1 and clears bit 5 | BL at 0x0808F650 in `func_0808F638` |
| `func_0808F638` | draws the render tree | BL at 0x08023210 in `func_080231F4` |
| `func_080231F4` | slot 6 of the frame list `data_03002710`, installed by `func_08123D50` and `func_08123E00` (`func_08006ADC(table, 6, func_080231F4)`; its address is in their pools at 0x08123DF8, 0x08123F14, 0x08124020, 0x08124098, 0x081241C8 and 0x08124234) | `func_08023F00` runs the list: `func_080069F4(data_03002710, 9)` at 0x08023FA8 |

The trace stops at `func_08023F00`. This case does not trace when that
module runs, or which objects carry piece lists in play.

## Behaviour

What `func_0801E710(x, z, depth, level, width, height)` computes. It is the
only reader of `data_0200F1B8`:
* **Its arguments.** `func_0801E954` passes:
  * the piece's projected position (`func_0801C918` plus the OAM offsets);
  * the piece's depth, x + z (`func_0801C918`'s third output);
  * the piece's level, y >> 4;
  * the OBJ size in tiles, log2. The tables `data_08149934[shape][size]`
    and `data_08149964[shape][size]` are the GBA OBJ dimensions; section 0
    checks all twelve.
* **The scan.** It scans the piece's footprint in the tile-owner map
  `data_0200D1A0`: 32 x 64 blocks of 16 x 8 pixels. Each block names the
  cell (px, level, pz) that drew it there.
* **The first qualifying tile decides.** A tile qualifies when its cell
  is at least as deep as the piece (depth (px + pz) * 32 + 32 >= x + z,
  0x0801E85E) and above the piece's level (0x0801E864). For the first
  such tile, with `data_0200F1D0 == 0`, the answer is:
  1. **base**, if the depths are equal, the cell is not the own cell, and
     a `data_0200F1A0[0..1]` entry within distance 1 of it is at least as
     tall as the own cell (0x0801E8B4);
  2. otherwise **base + 1**, if any `data_0200F1B8[0..2]` height is above
     the own cell's (0x0801E8CE);
  3. otherwise **base**, if the cell is a `data_0200F1A0[0..1]` entry
     taller than the own cell (0x0801E8F8);
  4. otherwise **base + 1** (0x0801E902).
* **No tile qualifies.** The answer is base. It is also base when layer 0
  is hidden.
* **The step.** base is `g_state_02007F40[2]` (`func_0801E630`). So
  base + 1 means "a cell in front of the piece and above it covers it".

What the bug changes. In the ROM, test 2 reads `data_0200F1B8[2]`, but
that entry holds (column, row + 1)'s height. So the test is in effect
`far[0] > own || far[1] > own`, and the diagonal is never compared.
`repro.py` records which exit each run takes, as instruction pairs inside
`func_0801E710`. base is 1 in these states, so base + 1 is 2:

| state (section) | own, (c+1, r), (c, r+1), diagonal | ROM `data_0200F1B8[2].height` | BUGFIX | ROM path, result | BUGFIX path, result |
|---|---|---|---|---|---|
| 1a | 2, 2, 1, 6 | 1 | 6 | test 2 fails, test 3 finds nothing, 4: **2** | test 2: **2** |
| 1b | 2, 2, 5, 1 | 5 | 1 | test 2 (far[1]): **2** | test 2 (far[1]): **2** |
| 2c | 2, 2, 3, 3 | 3 | 3 | test 2: **2** | test 2: **2** |
| 2d | (6, 6) has no floor | entry 2 not written | not written | test 2 fails, 4: **2** | test 2 fails, 4: **2** |
| 2e | column 15 | entry 2 not written | not written | test 2: **2** | test 2: **2** |

In every state:
* **The whole block.** All 0x31 bytes the function writes,
  [0x0200F1A0, 0x0200F1D1), equal a model of each build. The two builds
  differ only in `data_0200F1B8[2].height`. The case fills the block with
  0xA5 first.
* **The footprint.** In sections 1, 2 and 4, the footprint's four blocks
  are owned by a front cell at level 4, above the piece's level 2: the
  diagonal (6, 7), or (15, 7) in 2e.

## Impact

None. The stored height is wrong. But `func_0801E710` cannot let any
`data_0200F1B8` height change its answer:
* **What the heights decide.** They only choose between test 2 and tests
  3 and 4. Tests 2 and 4 give the same answer, base + 1. So a height
  matters only when test 3 can answer base.
* **What test 3 needs.** A qualifying tile whose cell is a stored
  low-side entry, (column - 1, row) or (column, row - 1), taller than the
  own cell. Entries that were not stored read (0, 0) with height 0. Their
  height is never above the own cell's, because heights are u8.
* **Why it never answers.** For a piece on the map:
  * Such a cell's depth is (column + row) * 32.
  * The piece's depth is x + z, with x in [column * 32, column * 32 + 31]
    and z in [row * 32, row * 32 + 31]. That is at least (column + row) * 32.
  * So the tile qualifies only when the two depths are equal.
  * Then test 1 runs first. The cell is not the own cell. Its own entry is
    within distance 0 of it, and taller than the own cell, so at least as
    tall. Test 1 answers base, and test 3 is never reached.
* **The other caller.** `func_0801EC28` is the only other caller of
  `func_0801E710`, from `func_0801D624`. It sets `data_0200F1D0 = 1`, and
  that skips the whole neighbour logic (0x0801E86E).

`repro.py` checks the argument:
* **The sweep (section 3).** It runs 1,500 random states: map sizes and
  heights, missing cells, the piece's position (corners, centres, edges),
  OBJ shape, size, offsets and flips, the hidden flag, and tile owners
  around the piece.
  * Both builds return the same result in all 1,500.
  * In 58 of them, the deciding tile reaches test 2 with only the
    diagonal above the own cell. There the ROM goes through tests 3 and 4
    and BUGFIX through test 2, to the same base + 1. The reverse never
    happens: the ROM's entry 2 repeats entry 1, so its test 2 passes only
    when BUGFIX's does.
  * The ROM's result also stays the same when every `data_0200F1B8` height
    is overwritten with 0, and with 0x7FFF, at the call (0x0801EBFE).
* **The grid (section 3b).** These are the states the argument turns on:
  * every mix of taller and lower neighbours around an own cell of height
    2 (2^5 mixes);
  * the piece at the cell's four corners and its centre;
  * the footprint owned by each of the nine cells around it, above the
    piece.

  That makes 1,440 states. The stored height differs in 720 of them and the
  path in 108; the result never differs.
* **Test 3 never answers.** Its exit, 0x0801E8F8 -> 0x0801E940, is never
  taken in either build. Tests 1, 2 and 4 are all reached.
* **The counterfactual (section 4).** This is what test 2 guards. Plant
  `data_0200F1A0[0] = (6, 7)`, height 4, at the call. That is a low-side
  entry in front of the piece, which `func_0801E954` never builds. The
  ROM's diagonal height 1 then gives base, through test 3. The fixed
  height 6 gives base + 1.

**Where the answer goes.** This is the chain a non-zero effect would have
taken. Section 0 checks the call sites, the +0x2E and +0x1E arguments and
the slot words. What the two IWRAM functions do comes from their merged
sources, `src/08A38D24.c` and `src/08A3915C.c`:
1. `func_0801EC78` stores the answer per piece at object + 0x2E
   (0x0808F500).
2. `func_0808F638` then calls slot 0x0839401C. That is `func_08A38D24`,
   whose IWRAM copy is at 0x03006170. It copies those bytes to object +
   0x1E, then raises the value of pieces that overlap pieces of another
   object.
3. `func_0808F638` passes object + 0x1E to the OAM builder in slot
   0x0839402C. That is `func_08A3915C`, at 0x030065A8 in IWRAM. It adds
   each byte to its piece's OAM priority (`oam->field.priority += *priority`).

So the answer is the piece's OBJ priority step. A wrong answer would draw
a piece in front of terrain that should cover it, or behind terrain that
should not. The bug produces no wrong answer.

## Developer intent

The intended value is the diagonal's own height:
`func_0801CC18(column + 1, row + 1)`. The evidence:
1. **The siblings.** The other five lookups each use the cell just stored
   in the same entry.
2. **The coordinates.** The function stores the diagonal's coordinates,
   (column + 1, row + 1), into entry 2 right before the lookup. It
   samples the diagonal only when both of its side neighbours exist, so
   the diagonal is meant as a third front sample.
3. **The reader.** `func_0801E710` treats the three `data_0200F1B8`
   heights alike: one loop, i = 0..2, over 8-byte entries (0x0801E8C8-
   0x0801E8D6).
4. **The loads.** The ROM's arguments are memory loads of entry 1's x and
   z (+8 and +0xC). The other five come from registers. The reviewed
   source writes every lookup as `func_0801CC18(entry.x, entry.z)`, and it
   matches. In that spelling, entry 2's line reads
   `func_0801CC18(data_0200F1B8[1].x, data_0200F1B8[1].z)`: the line of the
   entry-1 block above it, with only the destination index changed.

The likely slip is copy-and-edit. Nobody could have seen it in play,
because the answer does not depend on the value (Impact).

The same argument shows that test 2 never changes the answer at all.
Whether the developer meant test 4 to answer base, which would make
test 2 decide, cannot be told from the ROM. This case does not claim it.

## The fix

```c
        if (has_x && has_z) {
            data_0200F1B8[2].x = column + 1;
            data_0200F1B8[2].z = row + 1;
#ifdef BUGFIX
            data_0200F1B8[2].height = func_0801CC18(data_0200F1B8[2].x, data_0200F1B8[2].z);
#else
            data_0200F1B8[2].height = func_0801CC18(data_0200F1B8[1].x, data_0200F1B8[1].z);
#endif
        }
```

Why it is correct:
* **The cell.** It looks up entry 2's own cell, as the other five lookups
  do.
* **The bytes.** In every state of `repro.py`, the BUGFIX build stores
  exactly what a model of the intended sampling predicts.
* **The answer.** It changes no answer of `func_0801E710` (Impact). It
  corrects the stored value, nothing visible.
* **The build.** The BUGFIX compile is 728 bytes, against 724 for the
  default build. The default build still matches the ROM: tools/match.py
  says "MATCH - byte identical".

## Reproduction

```
python3 docs/bugs/0801E954/repro.py [path/to/baserom.bin]
```

What it does:
* **The builds.** It checks that the default build links to the ROM bytes
  [0x0801E954, 0x0801EC28), and that the -DBUGFIX build is 728 bytes.
* **The static checks (section 0).**
  * the faulty lookup and the five correct ones;
  * `func_0801E710`'s filters and exits, and its pool words;
  * the OBJ dimension tables;
  * the call chain to the OAM builder: BL targets, the +0x2E and +0x1E
    arguments, the slot words and their IWRAM offsets;
  * the reference scan for `func_0801E710`, `func_0801EC28` and each
    function in the chain (table above).
* **The RAM scan.** It checks every aligned ROM word in
  [0x0200F1A0, 0x0200F1D4), or in any EWRAM mirror of that range. Only
  `func_0801E710`, `func_0801E954` and `func_0801EC28` hold one.
  * It also finds one unaligned match, at 0x080FDE1F. That is not a
    literal word.
  * The nearest lower literals are 0x0200F117 and 0x0200F0DA, 0x89 and
    0xC6 bytes below. A register-indexed access from one of them is not
    excluded.
* **Code run from the ROM.** Nothing is stubbed:
  * `func_0801C918`, `func_0801CC7C`, `func_0801CD4C` and `func_0801CC18`;
  * `func_0801E710`, with `func_0801AD38`, `func_0801E630` and
    `func_0801E648`;
  * the `_call_via_r2` thunk;
  * the BufferInitializer image, copied to 0x03005E78 as `func_08002768`
    does.

  The BUGFIX build reaches the same ROM code through veneers.
* **Section 3's size.** `FFTA_SWEEP` sets the number of random states
  (default 1500).

It needs unicorn and the toolchain; see the header of `repro.py`. On the
compile lane it runs in 7 to 14 seconds and makes 148 assertions.
