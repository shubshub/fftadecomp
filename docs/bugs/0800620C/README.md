# func_0800620C: a 64x64 text map never completes its transfer

**Status: unreachable in FFTA. This is a latent library defect.** The only
reference to this task callback is in `func_080068D4`, and nothing calls
`func_080068D4` or holds its address (see "Trigger"). `repro.py` still runs
the ROM's own bytes as the task scheduler would, one call per frame, with an
entry of kind 3 (a 64x64 text map):
* The ROM never sets `done` after the fourth quadrant. The task never
  finishes, and from then on it queues a junk transfer every frame.
* The BUGFIX build moves on to the next entry and finishes.

## The bug

`func_0800620C(task, event, payload)` is a task callback. It sends a list of
16-byte tile-map entries (`TileEntry`) to VRAM. Each entry's `kind` gives:
* the screen size in bits 0-1;
* the map type in bits 4-5 (0x00 text, 0x10 affine);
* a plain fill when bits 6-7 are 0x40.

The task works through these states:

| state | what it does |
|---|---|
| 0 | spawn: copies the caller's entries into the payload |
| 0x100 | builds the next entry's map in a buffer (`data_0836D498[shape]` gives its width, height and size), clears the progress and moves to 0x101 |
| 0x101 | sends the map, one piece per frame. When the last piece has gone it sets `done`, which moves to the next entry (state 0x100) |
| 2 | finished: state 0x100 sets it after the last entry. `func_08005BB0` tests this as "task finished" |
| 1 | destroy: frees the buffer |

A text map is sent in 32x32 blocks. Each block is one `func_08000BAC`
request: 32 rows of 32 halfwords, source step `width * 2`, destination step
0x40. Each screen size has its own list of blocks, indexed by
`progress.consumed`:

| size | map | blocks | `done` set at |
|---|---|---|---|
| 0 | 32x32 | 1 | progress 0 (`mov sl, #1` at 0x0800648C) |
| 1 | 64x32 | 2 | progress 1 (0x080064F4-0x080064F6, shared with size 2) |
| 2 | 32x64 | 2 | progress 1 (0x080064F4-0x080064F6) |
| 3 | 64x64 | 4 | **never** |

The size-3 arms are at 0x08006516 (progress 0), 0x08006530 (1), 0x08006554
(2) and 0x08006574 (3):

```
08006574  ldr  r0, [r3, #8] ; adds r4, r0, #0x1040   ; source = buffer + 0x1040
0800657E  ...  r0 = entry->destination (four ldrb)
08006592  movs r2, #0xc0 ; lsls r2, r2, #5
08006596  adds r3, r0, r2                          ; destination += 0x1800
08006598  progress.consumed++ ; func_08000BAC(...)  ; no mov sl, #1 on this path
```

Progress 2 branches to 0x08006596 (`b` at 0x08006572) to share the last
instruction of progress 3, `adds r3, r0, r2`. The compiler can merge them
only because both arms end the same way after it. Progress 3 ends exactly
like progress 2, which is rightly not a last block and sets no `done`.

From progress 4 on, the inner switch takes no arm. `source` and
`destination` keep their initial 0 (0x08006458-0x0800645A), and the function
queues `func_08000BAC(request, 0, 0, 0x20, 0x20, 128, 0x40)`. `progress` is
a u16, so after 65536 frames it wraps and the four quadrants are sent once
more.

## Trigger and reachability

The trigger is any entry whose `kind & 0x33` is 3: a text map of screen size
3, plain fill or decoded.

**Nothing in FFTA can start this task:**
* The only reference to `func_0800620C` anywhere in the ROM is the literal
  0x0800620D at 0x08006900, in `func_080068D4` (`src/080068D4.c`). That
  function spawns the task through `func_08005B6C` with a payload of
  `count * 16 + 0x40` bytes.
* `func_080068D4` has no caller. I searched the ROM for:
  * Thumb BL pairs, and Thumb `b`/`b<cond>` within reach;
  * ARM B/BL/BLX at every word;
  * the literals 0x080068D4 and 0x080068D5 at every byte offset.

  None exists. For `func_0800620C` itself the same search finds only the
  0x08006900 literal.

The function belongs to the generic task and VRAM-transfer layer at the
start of the ROM. Its scheduler is `func_08005A24` and its spawner
`func_08005954`. Its sibling transfer callback `func_08005EF8` is just as
unused: its only reference is the literal at 0x080068A8 in its own spawner
`func_08006878`, which has no caller either (same search). The whole pair of
transfer tasks is library code that this game never starts. `src/08147830.c` documents
another part of FFTA's library code that is shared with an earlier Quest
title. The review of this function names this whole range as such shared
code. That attribution was not re-checked for this case, and nothing below
depends on it.

## Behaviour

`repro.py` section 1 uses a 64x64 fill map (kind 0x43) to 0x06008000,
followed by a 32x32 map (kind 0x40) to 0x0600E000. The task is spawned as
`func_08005954` does it and run as `func_08005A24` does it. After each frame
the VBlank consumer is played: every queued request is recorded and the queue
is emptied.

| frame | ROM | BUGFIX |
|---|---|---|
| 1-4 | quadrants buffer+{0, 0x40, 0x1000, 0x1040} -> 0x06008000+{0, 0x800, 0x1000, 0x1800} | the same |
| 4 (end) | state 0x101, entry 0 | state 0x100, entry 1 |
| 5 | queues 0x00000000 -> 0x00000000, 32 rows | frees the 0x2000-byte buffer, allocates 0x800 and sends entry 1 to 0x0600E000 |
| 6 | the same junk request | state 2: `func_08005BB0` returns 1 |
| 7-12 | the same junk request every frame. Still state 0x101 on entry 0, never finished, `progress.consumed` = 12 | (finished) |

Sections 2 and 3 run a 32x64 + 64x32 list and a single 32x32 map. There the
frames, requests, states and allocations are identical in both builds, and
both finish.

## Impact

None in FFTA, because the task cannot be started. If library code did start
it with a 64x64 text map:
* **The map itself appears correctly.** All four quadrants go out on frames
  1-4, the last one included.
* **The task never finishes.** It never reaches state 2, so a caller that
  waits on `func_08005BB0` waits for ever.
* **Later entries are never sent.**
* **The 0x2000-byte buffer stays allocated** until the task is destroyed.
* **One junk transfer per frame.** The VBlank consumer `func_080007C8` runs
  each request on DMA channel 0, because both addresses are below
  0x08000000. That request copies 32 rows from 0x00000000 (source step 128)
  to 0x00000000 (destination step 0x40), all inside the read-only BIOS
  page, so it writes nothing. The four real quadrants are sent again every
  65536 frames.

## Developer intent

Every other screen size sets `done` on its last block:
* size 0 on its only block;
* sizes 1 and 2 on their second block, through a shared tail.

The affine path sets it once `consumed >= size`. Size 3 is the only size
with more than two blocks.

The likely history is copy-and-edit. The four-block arm was grown from the
two-block arms. Their `done = 1` sits on the second block, which for size 3
is no longer the last, so it was rightly not copied there. It was then never
added to the new fourth block. The compiler's tail merge of progress 2 and
progress 3 (above) confirms that the fourth block ends like a middle block.

## The fix

```c
                case 3:
                    source = payload->buffer + 0x1040;
                    destination = entry->destination + 0x1800;
#ifdef BUGFIX
                    done = 1;
#endif
                    break;
```

The fourth quadrant is still queued on the same frame. The task then
advances to the next entry exactly as the other sizes do. Sizes 0-2 and the
affine path are unchanged (sections 2-3).

## Reproduction

```
python3 docs/bugs/0800620C/repro.py [path/to/baserom.bin]
```

What it does:
* Checks that the default build links to the ROM bytes, and that row 3 of
  `data_0836D498` is 64 x 64 tiles, 0x2000 bytes.
* Runs these unchanged from the ROM: memcpy, `func_08000BAC`,
  `func_08005BB0` and `_call_via_r2`.
* Stubs only the allocator, the free, the IWRAM fill callback and the two
  callees that fill entries never reach (`func_08005FC4`, `func_08000A98`).

It needs unicorn and the toolchain; see the header of `repro.py`.
