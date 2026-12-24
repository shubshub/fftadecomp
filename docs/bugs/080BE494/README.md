# func_080BE494: the AI counts a unit its attack does nothing to

**Status: reachable, as far as the code shows. Not observed in play.** This is the
bug of `docs/bugs/080BE5F4/` in a second function. That README explains the lists,
the missing entry and the value read from the BIOS page.

`func_080BE5F4` rates a spot for an action. `func_080BE494(search, tiles, count)`
rates a cone or a line, given its tiles. It has the same loop and lacks the same
test. `repro.py` shows it with the ROM's own code: a KO'd ally in the area of an
attack counts as hit.

## The bug

```
080BE552  movs  r4, #0                 ; no entry for the action: r4 = NULL
080BE554  movs  r1, #0xc
080BE556  ldrsh r0, [r4, r1]           ; record->value       <- BUG: r4 may be 0
080BE576  ldrsh r0, [r4, r1]           ; record->value again
080BE588  ldrb  r1, [r4, #0x11]        ; record->flags
```

The value read is 0x2004 or 0xC002, never 0, so the unit is not skipped.

## Trigger

The only caller is `func_080BFDB0`. `func_080C01D0` chooses it for most weapon
attacks, including actions that strike with the weapon, and for 11 other actions,
which strike in cones or lines: 0x67, 0x6E, 0x7F,
0x80, 0x81, 0x83, 0x92, 0xE7, 0x12C, 0x12E and 0x14E. `func_080C2314` finds no effect
of any of the 11 on a KO'd ally, so that ally has no entry for them. The ally is
still in the lists if the AI unit also has an action that works on it, such as a
revival. The same goes for a KO'd enemy. The second way to lose an entry, described
in `docs/bugs/080BE5F4/`, applies here too.

**Shown.** On the starting party's real records, the ROM's own code builds the
lists, forms the area of action 0x6E (four tiles) and returns 2 instead of 1.

**Not shown.** The area on one of the game's maps (the repro uses a flat field), a
complete AI turn, and the case of a weapon attack.

## Behaviour

The caster stands at (3, 4), a living enemy at (4, 4). A second unit changes the
result:

| the second unit | ROM | BUGFIX |
|---|---|---|
| KO'd ally at (5, 4), in the area | 2 | 1 |
| KO'd enemy at (5, 4), in the area | 2 | 1 |
| living ally at (5, 4) | -1 | -1 |
| KO'd ally outside the area | 1 | 1 |
| living enemy at (5, 4), entry with the value 0 | 1 | 1 |
| living enemy at (5, 4), entry missing | 2 or -1 | 1 |

-1 means that the attack would harm the AI's own side. Only the last row depends on
the BIOS word: 2 after a SWI, -1 after an IRQ.

## Impact

`func_080BFDB0` compares the counts of the positions it could attack from and
passes over any that is lower than the best so far. A position with a KO'd ally in
the area can win over an equally good one without. Nothing crashes. How often this
changes a decision was not measured.

## The fix

```c
#ifdef BUGFIX
                if (record != 0 && record->value != 0) {
#else
                if (record->value != 0) {
#endif
```

A unit without an entry is skipped, like one whose entry has the value 0.
`func_080BE1F4` and `func_080BDF9C` test for the missing entry in the same way.

## Reproduction

```
python3 docs/bugs/080BE494/repro.py [path/to/baserom.bin]
```

It checks that the default build links to the ROM bytes, then runs the six cases
above with the ROM's function and with the BUGFIX build, for both BIOS words. It
needs unicorn and the toolchain; see the header of `repro.py`.
