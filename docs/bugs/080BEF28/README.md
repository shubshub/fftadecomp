# func_080BEF28: the AI reads an action's flags through NULL, without consequence

**Status: reachable, as far as the code shows, and harmless. Not observed in play.**
When the AI looks for a place to use an ability, it looks up what the ability does to
its own unit. Some abilities do nothing to the unit that uses them, so there is no
record. The ROM reads the flags of the missing record before it tests for NULL. The
one bit it uses is 0 for every value the BIOS can return, and the result is the same
as with the test in the right order.

`docs/bugs/080BE5F4/` explains the lists, the records and reads from the BIOS page.

## The bug

```
080BF334  movs  r2, #0                 ; no record: r3 = NULL
080BF338  mov   r3, r8
080BF33A  ldrb  r1, [r3, #0x11]        ; action->flags       <- BUG: r3 may be 0
080BF33C  movs  r0, #1
080BF33E  ands  r0, r1                 ; only bit 0 is used
080BF342  bne   0x080BF3E8             ; set: skip this tile
080BF344  cmp   r3, #0                 ; the test for NULL comes here
```

## Trigger

`func_080C01D0` chooses this function for most abilities aimed at another unit. The
read happens when all of this holds:
* The unit stands inside the ability's area.
* The ability does nothing to the unit itself, so `func_080C26EC` makes no record.
* No tile farther from the target works. For a target on the other side, the search
  starts with the farthest tiles and passes over nearer ones once it has a place.
  Example: an enemy beside its target that can only act from its own tile.

Real units have such abilities. Of the game's 442 unit records, 42 contain a unit with
ability 0x6D, 5 one with 0x14C and 2 one with 0x151. All three cover the user's
tile, and the ROM's own code finds no effect on the user.

`docs/bugs/080BE5F4/` describes another way to lose a record: `func_080C2940` cuts
the other side's list to ten entries. That does not reach the unit's own record.
`func_080C1EB4` puts the unit that acts on its own side's list and takes it out of the
other one. The exception is a unit with flag 0x1000 (`func_080C8298`): it gets one list
with the units of both sides. Whether such a unit ever uses this search was not checked.
It would make no difference: the repro also covers a unit without a record on any list.

**Shown.** With an enemy from unit record 48 and its own ability 0x6D, the ROM's code
makes the lists, runs the whole search and reads address 0x11.

**Not shown.** A complete AI turn, and how often a battle gets there. The field in the
repro is flat, and the tiles the enemy can use are set by hand. In two of its scenes
the unit is also taken off its list by hand, for the lookup that finds no list at all.

## Behaviour

Code running from ROM gets the last BIOS opcode fetched (GBATEK, "GBA Unpredictable
Things"; the four values are those of the hardware test `bios/bios.asm` in
github.com/jsmolka/gba-tests). The byte at 0x11 is bits 8-15 of that word:

| last BIOS opcode | byte at 0x11 | bit 0 |
|---|---|---|
| 0xE129F000, after start-up | 0xF0 | 0 |
| 0xE25EF004, during an IRQ | 0xF0 | 0 |
| 0xE55EC002, after an IRQ | 0xC0 | 0 |
| 0xE3A02004, after a SWI | 0x20 | 0 |

So the tile is not skipped here, and the test for NULL that follows works as intended.
The ROM and the BUGFIX build leave the same search state, byte for byte, in all five
scenes of the repro and for all four words. The repro also sets the flags of an existing
record by hand, to show that bit 0, and only that bit, decides there.

As a control, the repro also uses a made-up word with that bit set. Then the two
builds choose differently, so the comparison would notice a difference.

For 0x6D, 0x14C and 0x151 the bit could not matter in any case: the next test,
`func_080CCD50(action, 11)`, skips the tile.

## Impact

None. The search ends the same way, and nothing crashes.

## Developer intent

A missing record was expected: the next line tests for it. The flags test was most
likely put in front of that line later, or the two were written in the wrong order.

## The fix

```c
#ifdef BUGFIX
                if (action && (action->flags & 1))
#else
                if (action->flags & 1)
#endif
                    continue;
```

## Reproduction

```
python3 docs/bugs/080BEF28/repro.py [path/to/baserom.bin]
```

It checks that the default build links to the ROM bytes, then runs the search with the
ROM's function and with the BUGFIX build. It needs unicorn and the toolchain; see the
header of `repro.py`.
