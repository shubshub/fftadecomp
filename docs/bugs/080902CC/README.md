# func_080902CC: letters that stand at their places are divided 0 by 0, without consequence

**Status: reachable and harmless. Shown by running the ROM's code, not observed in play.**
The function animates one of two texts after a battle: its letters slide in from both
sides. The sign of the way a letter still has to go is computed as `distance / |distance|`.
For a letter that has arrived, that is 0 / 0. The ROM's division routine returns 0, which
is the sign the code needs. The same loop also goes on with the letter after the last
one, and for the longer text that lies behind the array.

## The bugs

```
08090492  adds  r2, r0, #0     ; step = distance / (split - j + 4)
08090496  cmp   r2, #0
08090498  bne   0x080904AA
0809049A  adds  r1, r6, #0     ; r1 = |distance|             <- BUG 1: may be 0
0809049C  cmp   r6, #0
0809049E  bge   0x080904A2
080904A0  rsbs  r1, r6, #0
080904A2  adds  r0, r6, #0
080904A4  bl    __divsi3       ; step = distance / |distance|
```

The right side has the same code, with its division at 0x08090530.

**Bug 2.** `state->right` counts up to the number of letters and stays there until the left
side is finished too. In that time the function still moves "letter" number
`state->right`. With 14 letters this is `entries[14]`, one behind the array of 14: its `x`
is the low half of `motion[0].velocity`, and the ROM loads and stores it (0x0809050C,
0x0809053C, 0x08090540).

## Trigger

* `func_08092784` starts the effect through `func_0809185C` when a battle ends with result 2
  of `func_0809A900`. Bit 0x10 of the cursor flags chooses between the two texts, with 14 or
  11 letters. Which words they show wasn't looked up.
* Bug 1 happens in every such effect, at least once for each letter.
* Bug 2 needs the right side to finish first. It does with both texts, but with 11 letters
  the extra entry, number 11, still lies inside the array and is never drawn.

| text | passes of sliding | 0 / 0 on the left | 0 / 0 on the right | behind the array |
|---|---|---|---|---|
| 14 letters | 244 | 8 | 69 | yes |
| 11 letters | 173 | 6 | 5 | no |

On the right side, 6 of the 69 are the six letters; the other 63 are the entry behind them.

## Behaviour

* **Bug 1:** `__divsi3` (0x081426B8) returns 0 for a divisor of 0, so the letter stays where
  it is. This is the ROM's own routine, not the division of the BIOS.
* **Bug 2:** phase 7 sets all speeds in `motion` before phase 8 uses them, so the changed
  value is never used.

## Impact

None that a player can see. The repro plays both texts to the end with the ROM's code and
with the fix, and all sprites are drawn in the same places in every pass. In C, 0 / 0 and
the access behind the array are undefined, so another compiler could behave differently.

## Shown, and not shown

* **Run on the ROM's code:** both texts from their own set-up functions to the end, with the
  game's letter tables. Allocation, decompression, transfers, sound and palette fades are
  stubs, and a fade counts as finished as soon as the effect asks.
* **Made up:** if the first fade lasted longer than the slide, `state->left` would be -1 and
  the function would also store into the low half of `state->first`. That pointer isn't used
  any more by then. The game gives that fade a duration of 128, and the slide takes 173 passes or
  more, so this shouldn't happen. That both count the same frames wasn't checked.
* **Read only:** how the battle code starts the effect.

## Developer intent

`step` is a slowing slide: a part of the remaining way, and at least 1 pixel in the right
direction. The line was most likely meant for a short way, not for none.

## The fix

```c
if (j < 0)
    j = 0;                              /* the left side, finished */
...
if (j >= data_0200F49C)
    j = data_0200F49C - 1;              /* the right side, finished */
...
if (step == 0 && distance != 0)
    step = distance / (distance < 0 ? -distance : distance);
```

A side that is finished stays on its last letter, which has distance 0 and doesn't move.

## Reproduction

```
python3 docs/bugs/080902CC/repro.py [path/to/baserom.bin]
```

It checks that the default build links to the ROM bytes, then plays both texts and the
made-up case with the ROM's function and with the BUGFIX build. It needs unicorn and the
toolchain; see the header of `repro.py`.
