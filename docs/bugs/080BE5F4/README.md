# func_080BE5F4: the AI counts a unit its action does nothing to

**Status: reachable, as far as the code shows. Not observed in play.** When the AI
rates a spot for an area action, it counts the units there that the action would
help. A unit whose list has no entry for the action is counted too, because the
ROM reads the missing entry through a NULL pointer.

`repro.py` shows it with the ROM's own code: a KO'd ally in the area of a heal
counts as healed.

## The bug

For each unit the AI keeps a list of the actions that do something to it.
`func_080BE5F4(search, x, y, ...)` goes through the units in the action's area and
looks up the action in each unit's list. The lookup returns NULL when there is no
entry, and the function does not test for that:

```
080BE6E0  ldrh  r0, [r1, #4]           ; the entry's action
080BE6E4  beq   0x080BE714             ; found: r4 = the entry
080BE6EE  blt   0x080BE6DE             ; next entry
080BE6F0  movs  r4, #0                 ; not found: r4 = NULL
080BE6F2  movs  r2, #0xc
080BE6F4  ldrsh r0, [r4, r2]           ; record->value       <- BUG: r4 may be 0
080BE6F6  cmp   r0, #0
080BE6F8  beq   0x080BE77C             ; value 0: skip the unit
```

Address 0xC lies in the BIOS. Code running from ROM reads the last BIOS opcode
fetched there (GBATEK, "GBA Unpredictable Things"): 0xE3A02004 after a SWI,
0xE55EC002 after an IRQ. The halfword is 0x2004 or 0xC002, never 0, so the unit is
not skipped.

## Trigger

**Who gets a list.** `func_080C1EB4` takes the units on the field and
`func_080C1B8C` copies them, leaving out only units with certain status flags. It
does not test for KO, so a KO'd unit gets a list.

**What is in it.** `func_080C26EC` keeps an action only if `func_080C2314` finds at
least one effect on the unit. So an entry is missing whenever the action does
nothing to that unit. `func_080C2940` later drops units without any entry, but
keeps those with an entry for some other action.

The main example in `repro.py`:
* The AI unit has a heal (action 1) and a revival (action 5).
* A KO'd ally gets an entry for the revival and none for the heal.
* The heal covers five tiles, the chosen one and its four neighbours. The KO'd
  ally lies on one of them.

**A second way.** `func_080C2940` also cuts the lists of the enemy side to ten
entries, or eleven with the plain attack. A living enemy with more could lose the
entry of an action that does hit it. Whether a real unit gets past ten was not
checked; `repro.py` removes such an entry by hand.

**Shown.** On the starting party's real records, the ROM's own code builds the
lists, forms the heal's area and returns 2 instead of 1.

**Not shown.** The area on one of the game's maps (the repro uses a flat field), and
a complete AI turn. So the example does not say how often a real battle gets there.

## Behaviour

A hurt ally stands at (5, 4), a KO'd ally lies at (6, 4). The count is the
function's result. For a KO'd unit it is the same for both BIOS words:

| heal at | allies it helps | ROM | BUGFIX |
|---|---|---|---|
| (5, 4) | 1 | 2 | 1 |
| (7, 4) | 0 | 1 | 0 |

`func_080BDECC` gives the KO'd unit a value of 0. That passes the test for harmful
spots, and the unit is counted.

With the second ally hurt instead of KO'd, or with an entry whose value is 0, both
builds return the same.

For a living enemy without its entry the BIOS word matters, because 0xC002 is
negative as a halfword. A harmful area action (0x0A) that reaches two enemies, one
of them without its entry:

| last BIOS opcode | ROM | BUGFIX |
|---|---|---|
| 0xE3A02004 (after a SWI) | 2 | 1 |
| 0xE55EC002 (after an IRQ) | -1, "harms the wrong side" | 1 |

## Impact

The callers use the count to choose where to act:
* `func_080BE7AC` sorts the spots by this count, and the AI tries them in that
  order. In the example, with the ally at (5, 4) as the target, the KO'd ally's own
  tile rises from fourth place to second. (It only considers spots around the
  target, so it would not try (7, 4) here; that row shows the function alone.)
* `func_080BE8E0` prefers the spot with the higher count. A KO'd unit can tip that.

Nothing crashes: the read is a plain load from the BIOS page. How often the choice
changes in a battle was not measured.

## Developer intent

A missing entry was expected. The same lookup is followed by a test for NULL in
`func_080BE1F4` and `func_080BDF9C`. Here it was forgotten. `func_080BE494`, which
rates cones and lines, has the same loop, also without the test
(`docs/bugs/080BE494/`).

## The fix

```c
#ifdef BUGFIX
                if (record != 0 && record->value != 0) {
#else
                if (record->value != 0) {
#endif
```

A unit without an entry is skipped, like one whose entry has the value 0.

## Reproduction

```
python3 docs/bugs/080BE5F4/repro.py [path/to/baserom.bin]
```

What it does:
* Checks that the default build links to the ROM bytes.
* Creates the units and fills their lists with the ROM's own code.
* Rates both spots with the ROM's function and with the BUGFIX build: with the ally
  KO'd, with it hurt, and with an entry of value 0.
* Sorts the spots with `func_080BE7AC`, and rates a harmful action against an enemy
  without its entry.
* Does all of this for both BIOS words.

It needs unicorn and the toolchain; see the header of `repro.py`.
