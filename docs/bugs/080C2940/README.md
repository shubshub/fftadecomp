# func_080C2940: a missing break inserts every target twice, and a sort test reads the wrong result

**Status: both bugs are reachable from the two calls `func_080C045C`
makes, with ordinary game states.** `repro.py` runs the ROM's own bytes
through those calls.
* **Bug 1** (0x080C2B1A, the key switch): case 3 has no `break`. Each
  target is inserted into the ordering tree twice, and the ranked list
  holds it twice. With seven or more targets the tree has more nodes than
  the 13-slot node buffer and OUT have room for, and the ROM writes past
  both.
* **Bug 2** (0x080C2D5C, the side-0 sort): the test "result J lists effect
  0x10, so it keeps its place" reads result I instead of result J, where I
  is the entry's index in the group. The entry's results come out in a
  different order.

I have not recorded either bug changing a decision in a running game (see
"Impact").

## What the function does

`func_080C2940(object, mode, side, out)` builds the ranked target list of
one of the two result groups of the object `func_080C47A8` allocates.
Group 0 is at +0x5C and group 1 at +0x2968. Each group holds up to 13
entries of 0x328 bytes: an owner and up to 40 results of 0x14 bytes. The
results are the AI's candidate actions on that owner, as described in
`docs/bugs/080C2314`. Each result holds its effect list at +4 (count at
+0xA) and its predicted `total` at +0xC. A positive total is damage and a
negative total is healing.

For every entry with results, the function does three things:
* It keys the entry by one statistic chosen by `mode & 0x7F` (the switch
  at 0x080C2AAA, jump table 0x080C2AC4), read through `func_080C7EA4`.
* It inserts the entry into a `func_080C799C` tree with `func_080C7AB4`.
* It reorders the entry's results. The rules differ for side 0 and side 1.

It then walks the tree into a 13-slot node buffer (`func_08022840(0x34)`
at 0x080C2968). The walk is `func_080C7B9C` (lowest key first) when bit
0x80 of `mode` is set, and `func_080C7BC8` (highest first) otherwise. The
function copies the entries into OUT, a group of the same 0x290C-byte
shape, in walk order. Mode 8 first draws the mode from the object's choice
list (see "Trigger").

## Bug 1: case 3 runs on into case 1

The switch's jump table at 0x080C2AC4 sends case 1 to 0x080C2B1E and case
3 to 0x080C2B00:

```
080C2B00  movs r0, #0xca ; lsls r0, r0, #2    ; 0x328, the entry size
080C2B04  adds r4, r7, #0 ; muls r4, r0, r4   ; i * 0x328
080C2B08  add  r4, sb                         ; &group->entries[i]
080C2B0E  movs r1, #0x15
080C2B10  bl   func_080C7EA4                  ; key = stat 0x15 of the owner
080C2B1A  bl   func_080C7AB4                  ; insert (tree, entry, key)
                                              ; no branch: case 3 ends here  <- BUG
080C2B1E  movs r0, #0xca ; ...                ; case 1 (table entry 1)
080C2B2C  movs r1, #0x18
080C2B2E  bl   func_080C7EA4                  ; key = stat 0x18
080C2B38  bl   func_080C7AB4                  ; the same entry, inserted again
080C2B3C  adds r5, r7, #1 ; str r5, [sp, #0x54]
080C2B40  b    0x080C2CDA                     ; end of the switch (break)
```

Every other case makes one insert and reaches the end of the switch at
0x080C2CDA:
* most by a branch. Case 0, for example, ends `b 0x080C2C5E` (0x080C2AFE),
  which is its insert followed by `b 0x080C2CDA`;
* case 6, the last block, by running into it.

Case 3 alone runs into another case.

With N targets the tree holds 2N nodes, keyed alternately by stat 0x15
and stat 0x18:
* **N <= 6.** OUT lists every target twice. The order mixes the two keys,
  so neither statistic ranks the list.
* **N >= 7.** 2N is more than the 13 slots of the node buffer and the 13
  entries of OUT. `repro.py` follows the ROM through both overruns:
  * The tree walk's callback `func_080C7E68` writes the fourteenth node
    pointer at 0x080C7E6A, one word past the buffer, into whatever follows
    it in the arena. The case lets that one write through.
  * The walk returns 14, and the copy loop copies 14 entries into OUT. OUT's
    thirteen entries end where its count begins: `entries[13]` would start
    at +0x2908, the halfword count itself.
  * The fourteenth copy's first store, `str` at 0x080C30D2, writes that
    entry's owner pointer over the count. The count becomes the pointer's
    low half: 260 (0x104) in the case. The run stops there.

  What follows is a static reading of the code, not emulated. The loop
  re-reads the count (0x080C30D4), so its next stores and the copy of the
  results go to `out + 0x328 * count`, an address set by the pointer's low
  half. For the side-1 call, OUT is `func_080C045C`'s `sides[1]` at state
  +0x2980, so that address is far past OUT and the rest of the state. The
  loop then goes on from the new count.

## Bug 2: the side-0 sort tests result I

For each pair of results j < k of entry i, the side-0 rules decide whether
to swap them. The first rule keeps the pair as it is when result j lists
effect 0x10. The second moves result k ahead when it lists effect 0x10.
The ROM computes both results' addresses, then tests a third one:

```
080C2D1A  str  r0, [sp, #0x38]                ; j * 0x14
080C2D34  adds r2, r7, #0 ; muls r2, r5, r2   ; i * 0x328 (r5 = 0x328, 0x080C2CF8)
080C2D38  ldr  r3, [sp, #0x38] ; adds r0, r3, r2
080C2D3C  mov  r5, sb ; adds r3, r5, r0       ; r3 = &entries[i] + j * 0x14
080C2D40  movs r0, #0x10 ; ldrsh r6, [r3, r0] ; first  = results[j].total
080C2D44  lsls r1, r4, #2 ; adds r0, r1, r4 ; lsls r0, r0, #2 ; adds r0, r0, r2
080C2D4C  adds r2, r5, r0                     ; r2 = &entries[i] + k * 0x14
080C2D4E  movs r0, #0x10 ; ldrsh r5, [r2, r0] ; second = results[k].total
080C2D54  ldr  r1, [sp, #0x20] ; cmp r1, #0 ; beq 0x080C2D5C   ; side == 0
080C2D5C  movs r0, #0xcf ; lsls r0, r0, #2    ; 0x33C = 0x328 + 0x14
080C2D60  muls r0, r7, r0                     ; i * 0x33C               <- BUG
080C2D62  add  r0, sb ; adds r0, #4           ; &entries[i].results[i]
080C2D68  ldrh r1, [r0, #0xa]                 ; its effect count
080C2D78  ldrh r0, [r1] ; cmp r0, #0x10 ; beq 0x080C2E50   ; lists 0x10: keep the pair
080C2D8E  mov  r3, r8 ; adds r0, r3, r4 ; ... ; add r0, sl  ; the second rule: result k
```

A hit at 0x080C2E50 returns 1 to 0x080C2D88, which branches to the inner
loop's next k (0x080C2FC4). The second rule's address uses k correctly
(0x080C2D8E-0x080C2D96, `sl` = `&entries[i]`).

`i * 0x33C` is `entries[i].results[i]`. The compiler folds the two
strides into one multiply only when both indices are the same variable.
The test therefore reads result I of the entry. Two results are affected:
* **I >= 1.** For every j, the first rule looks at result I instead of
  result J:
  * When result I lists effect 0x10, no pair of the entry is ever
    reordered.
  * When it does not, a result J that lists 0x10 is not protected, and a
    later result can be moved ahead of it.
  * When I is at or past the entry's result count, the test reads one of
    the unused slots of the 40.
* **I = 0.** Result I is result J only for j = 0. An entry at index 0
  with three or more results is affected at j >= 1.

## Trigger and how often it happens in play

**The call chain.** All of these are BL calls.

| function | called from | role |
|---|---|---|
| `func_080C2940` | `func_080C045C`, 0x080C077C (mode 8, side 1, OUT = `sides[1]`) and 0x080C078A (mode 0x87, side 0, OUT = `sides[0]`) | ranks one group |
| `func_080C045C` | `func_080C1438` | the step function of the AI module whose state lives at 0x020101F8; phase 2 makes both calls |
| `func_080C1C38` | `func_080C47A8`, 0x080C47D8 | fills the object's choice list at +0x5276 and returns its length (+0x527E) |

**Bug 1** needs the mode-8 call to draw choice 3 (mode 3, highest first)
or choice 4 (mode 0x83, lowest first):
* `func_080C1C38` classifies each id in the object's list (+8, count
  +0x58) by the handler byte (+1) of the `data_08553E70` records that
  `func_080CCD50(id, 9)` lists (`src/080B4C90.c` names that byte).
* Its jump table at 0x080C1CAC maps handlers 8, 27, 56, 76 and 77 to
  category 3 and handler 5 to category 4. Eleven of `data_08553E70`'s
  rows 0-255 carry a category-3 handler and one carries handler 5.
* It writes the categories sorted by how often they occur.
* The draw takes `choices[n]` when `func_08002804() % 101 > 50`, about
  one time in two, and takes the last choice unconditionally.

So whenever the object's list includes such an id, the call can rank
side 1 by stat 0x15. The overrun then needs seven or more of side 1's entries to
have results.

**Bug 2** needs the side-0 call. Mode 8 sets `side` to 0x80 before the
loop, so the mode-8 call never runs the side-0 rules. The bug also needs
an entry with at least two results whose effect-0x10 answer for result I
differs from that for some result J. Effect 0x10 is a mode-0 effect with
sign -1 in the kind table `data_083A87B0` (`func_08133970` reads the
mode).

## Behaviour

`repro.py` runs both builds from the same memory states:
* The choice list holds only the choice under test, which the draw takes
  unconditionally as the last choice.
* Every unit is at full HP.
* `func_08002804` returns 0.

Bug 1. Three targets have stat 0x15 values 40, 10 and 25 and stat 0x18
values 7, 50 and 20. Section 3 uses seven targets.

| section | ROM inserts | ROM walk returns | ROM OUT | BUGFIX OUT |
|---|---|---|---|---|
| 1: choice 3, mode 3 (highest first) | 6: each target by 0x15, then by 0x18 | 6 | 2, 1, 3, 3, 2, 1 | 1, 3, 2 |
| 2: choice 4, mode 0x83 (lowest first) | 6 | 6 | 1, 2, 3, 3, 1, 2 | 2, 3, 1 |
| 3: choice 3, seven targets | 14 | 14 | the 14th node pointer lands one word past the node buffer; the 14th copy writes unit 1's owner pointer over OUT's count (13 becomes 260), and the run stops | 7, 6, 5, 4, 3, 2, 1 |

The walk's count is r0 after the walk returns (0x080C3094): the tree itself
holds two nodes per target. In section 3, unit 1 is the 14th node because
its stat 0x15 key (10) is the lowest of the fourteen keys, and the walk is
highest first.

Bug 2. The entry at group index 1 holds two results: A, which lists
effect 0x10 (total -30), and B, an HP heal (effect 0x26, total -20).

| section | order before | ROM tests | ROM after | BUGFIX after |
|---|---|---|---|---|
| 5 | A, B | result 1 (B): no 0x10, so it swaps | B, A | A, B |
| 6 | B, A | result 1 (A): 0x10, so it keeps the pair | B, A | A, B |

Two non-trigger sections give identical results in both builds:
* Section 4: mode 1, which is case 1 itself.
* Section 7: B, A in the entry at group index 0, where both builds test
  result 0 and move A ahead.

Every section also asserts that neither build writes outside an allocated
block or over OUT's count, apart from the two overruns of section 3, and
that neither calls a function the case does not expect.

## Impact

Phases 3-5 of `func_080C045C` (`src/080C045C.c`) walk side 0 and then side
1 in OUT order. Within each candidate they try the choices in order:
* Side 0 takes only choices with a negative score (healing).
* Side 1 takes only choices with a positive score (damage).
* The first choice whose position search succeeds is committed.

So the order that `func_080C2940` returns is the order in which the AI
considers its options.
* **Bug 1.** The damage side's targets come in an order that neither
  statistic gives. In section 1 the walk starts with unit 2, whose stat
  0x18 is the largest key, where stat 0x15 puts unit 1 first. Each target
  is considered twice, which repeats every position search that fails.
  With seven or more targets, the ROM writes past the node buffer and then
  past `sides[1]`. That is memory corruption whose effects depend on what
  the arena and the state hold there.
* **Bug 2.** Within one healing target, the AI tries the HP heal B before
  A, the result with effect 0x10, which the rules put first (sections 5 and
  6). A result with effect 0x10 is tried first only by chance: when result
  I happens to agree with result J.

The case shows the wrong order and the overrun, not a decision recorded in
a running game.

## Developer intent

* **Bug 1.** Every other case of the switch ends with `break`, and each
  case keys by a single statistic. The node buffer has 13 slots, the size
  of a group, which is one node per target. The fall-through is a
  forgotten `break`.
* **Bug 2.** Every other test of the sort reads result j or result k
  through the per-pair addresses (`r3` for j, `sl` + k * 0x14 for k), and
  the second rule mirrors the first with k. `results[i]` for `results[j]`
  is a slip of one index. The ROM's single multiply by 0x33C is the
  evidence that both indices were written as `i`.

## The fix

```c
        case 3:
            func_080C7AB4(tree, &group->entries[i],
                          func_080C7EA4(group->entries[i].owner->actor, 0x15));
#ifdef BUGFIX
            break;
#endif
        case 1:
```

```c
#ifdef BUGFIX
                    if (has_effect(&group->entries[i].results[j], 0x10))
                        continue;
#else
                    if (has_effect(&group->entries[i].results[i], 0x10))
                        continue;
#endif
```

Everything else is unchanged. Mode 1 and the side-0 sort at group index 0
behave as in the ROM (sections 4 and 7).

## Reproduction

```
python3 docs/bugs/080C2940/repro.py [path/to/baserom.bin]
```

What it does:
* Checks that the default build links to the ROM bytes, and that the
  ROM's case 3 calls the insert at 0x080C2B1A and runs on into case 1.
* Runs the ordering tree, the record getter, the effect-kind lookup, the
  division runtimes, agbcc's `_call_via_rN` thunks and the boot IWRAM
  image's clear from the ROM. The full list is in the header of
  `repro.py`.
* Stubs the arena allocator with a guard that stops the run at the first
  write outside a live block. Section 3 lets the one word after the node
  buffer through and records it. A word store over OUT's halfword count
  from the function's own code also stops the run.
* Also stubs the random number generator and `func_080C13C8`, and records
  their calls.
* Calls the function as `func_080C045C` does (mode 8 with side 1, mode
  0x87 with side 0), plus mode 1 directly.

It needs unicorn and the toolchain; see the header of `repro.py`.
