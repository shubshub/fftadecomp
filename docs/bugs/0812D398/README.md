# func_0812D398: the chance to remove a weak target divides by 0, without consequence

**Status: reachable, as far as the code shows, and harmless. Not observed in play.**
The function works out the chance that one of the abilities 0x5B, 0x7E and 0xB5
removes its target from the battle. It computes a limit for the target's hit points
and divides by it. For a weak target and an acting unit with many kills the limit is
0. The ROM's division routine returns 0 then, and the chance comes out as 0, the same
as with a limit of 1.

## The bug

```
0812D3D8  ...                          ; rate = removals * 10 + 50 - kills
0812D3E6  movs  r4, #1                 ; at least 1
0812D3F6  bl    __udivsi3              ; limit = maximum hit points * rate / 100
0812D406  muls  r0, r6                 ; (limit - hit points) * 100
0812D408  adds  r1, r4, #0             ; limit                     <- BUG: may be 0
0812D40A  bl    __divsi3
```

`rate` can't be 0, but the division by 100 rounds down. `limit` is 0 whenever the
maximum times `rate` is below 100.

## Trigger

* `kills` is the byte at +0xF1 of the acting unit's record (`func_080C7EA4`, number
  0x39). Seven places raise it by 1, up to 255: 0x080A2688, 0x080A2C08, 0x080A2D4A,
  0x080A31E4, 0x080A330E and 0x080A360C in `func_080A23B8`, and 0x08132AFA. No code
  was found that lowers it, also not at the end of a battle.
* `removals` is the byte at +0xF4 of the acting unit's record (number 0x3C). Only a
  success with ability 0x5B raises it (0x080A369C to 0x080A36C0), and it does so in the
  record of the target. (0xB5 raises +0xF5, every other ability +0xF3.) So nothing the
  acting unit does makes up for its own kills.

So a unit with 50 kills that ability 0x5B never removed has `rate` 1, and every target
with a maximum below 100 triggers the bug. With 48 kills, `rate` is 2 and the maximum
must be below 50.

Weak targets exist at any stage. When the ROM's own code makes the units of all 2,850
records in the game's data, 2,601 of them pass this function's two tests on the target.
With a clan of level 20, 783 of those have a maximum below 100; with a clan of level 50,
772. Most records have a fixed level. Whether all of these units stand in battles was
not checked.

The function is entry 8 of the chance table at 0x083A8678 (`src/08131378.c`). Only the
effects 157, 187 and 191 name this entry, and only these abilities use them:

| ability | list, row | job |
|---|---|---|
| 0x5B | 1, 17 | 3 |
| 0xB5 | 1, 130 | 12 |
| 0x7E | 2, 14 | 14 |

`func_0812DBA8` is a second caller.

**Shown.** With units made by the ROM's code, the ROM's function divides by 0 in these
states and returns 0.

**Not shown.** A whole battle, and how often a player gets there. The search for code
that lowers the kill counter sees only stores with a direct offset.

## Behaviour

`__divsi3` (0x081426B8) returns 0 for a divisor of 0. Then:

| | ROM | with the fix |
|---|---|---|
| quotient | 0 | not computed |
| `value` = 100 - quotient | 100 | |
| chance = 100 - `value` | 0 | 0 |

The formula gives a chance above 0 only if the target has fewer hit points than
`limit`. With a limit of 1, a target that is still standing has at least as many, so
the chance is 0 there too. A limit of 0 continues that.

The repro compares both builds over 7,436 states with one hit point left. In 643 of
them the ROM divides by 0. The chance is the same in all states.

## Impact

None. The chance is 0, and the ability fails. In C, a division by 0 is
undefined, so another compiler or another division routine could behave differently.

## Developer intent

`rate` is set to 1 when it isn't positive. Most likely that was meant to keep the
divisor from 0. The later division by 100 was overlooked.

## The fix

```c
#ifdef BUGFIX
    if (limit == 0)
        return 0;
#endif
```

## Reproduction

```
python3 docs/bugs/0812D398/repro.py [path/to/baserom.bin]
```

It checks that the default build links to the ROM bytes, then runs the ROM's function
and the BUGFIX build in eight states and in the sweep above. Four of the eight have a
limit above 0. It needs unicorn and the toolchain; see the header of `repro.py`.
