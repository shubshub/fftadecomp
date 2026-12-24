# func_0803197C: state 47 starts the pending entries, then overwrites that state with 0x30

**Status: reachable in ordinary travel, by the code. Not played.** The
effect is a delay, not a loss.
* The trigger: task 1 (`func_080447B4`) finishes with nothing selected while
  location events are pending (`panel->field_8b != 0`).
* State 47 then runs the block that starts to show the events, which
  stores state 0x0D. It falls through into the plain return, which stores
  state 0x30.
* State 0x30 goes to state 5, and state 5's own copy of the block starts
  0x0D on the next pass. Nothing is lost.

`repro.py` runs the ROM's own bytes:
* **ROM:** state 0x30 on the first pass, state 5 on the second, state 0x0D
  on the third, with `field_8b` untouched.
* **BUGFIX:** state 0x0D on the first pass.

## The bug

**How the function is called.** `func_0803197C(void *unused, u8 *state)` is
the state machine of the world map, task 0 of the map's task runner
`data_03002720`:
* The runner is a `Table` that holds handler words and one phase byte per
  task (`flags`, at +0xC).
* `func_08030200` installs the function with `func_08006ADC(&data_03002720,
  0, func_0803197C)`, and `state` is `&flags[0]`.
* One call is one pass of a 256-entry switch on `*state` (jump table
  0x080319A4). Every pass ends in the common tail at 0x08034C62.

**How state 47 is reached.** State 46 starts a trip. It does the following:
* installs `func_080447B4` as task 1 (`func_08006ADC(&data_03002720, 1,
  ...)`);
* clears the panel's enabled bit;
* sets `data_0201F460 = 5`;
* goes to state 47.

**What task 1 does.** `func_080447B4` (`Parked/080447B4`) moves the party
from place to place. It is a phase switch on `flags[1]`. In phase 2 it
computes the panel's result:
* it stores `field_8b = func_080CFAD4(panel->choices, 0x1F)`
  (0x08044B44-0x08044B4E): the number of location events of this arrival, with
  one entry for each in `panel->choices`. This is the only call of
  `func_080CFAD4`, which goes through the 30 records of the map's locations;
* it stores `field_a4`, `field_a9` and `field_aa`;
* it then moves to phase 4, or to phase 3 and later 4.

Phase 4 is its last phase: its `case 4` does nothing.

**The decision ladder.** State 47 checks whether task 1 has finished
(`flags[1] == 4`). If it has, it acts on the result in this order:
1. `field_a4` (a mission or an encounter);
2. `field_ae` / `field_ad` (state 0x28);
3. `field_ac` (0x29);
4. `reason` 1 or 2;
5. otherwise: the block below, then the plain return.

```
08033C28  adds r0, r2, #0 ; adds r0, #0x8b ; ldrb r0, [r0]
08033C2E  cmp  r0, #0 ; beq 0x08033C96               ; field_8b == 0: the plain return
08033C32  ...                                       ; highlight, visible off; data_030009E0 modes 6;
                                                    ; field_910 = 0; locked off
08033C86  bl   func_0804413C                        ; panel->state = 4
08033C8A  movs r0, #0 ; bl func_08035844             ; panel disabled, modes[1] = 0, hide draw
08033C90  movs r0, #0x0d ; ldr r3, [sp, #0x2c]
08033C94  strb r0, [r3]                             ; *state = 0x0D                      <- no exit
08033C96  ldr  r1, [g_state_03002810] ; ...          ; the plain return:
08033C9C  adds r0, #0xaa ; ldrb ; cmp #0 ; bne       ;   if field_aa == 0
08033CA4  ldr  r5, =0xF3D ; ... ; strb #1            ;     modes[0] = 1
08033CB2  ...                                       ;   locked off
08033CBC  ldr  r1, =data_0201F460 ; movs r0, #5 ; strb ;   data_0201F460 = 5
08033CC2  movs r0, #0x30 ; bl 0x08034A8E             ;   *state = 0x30 (strb at 0x08034A90), tail
```

The block stores 0x0D inline and runs on into the plain return. That return
overwrites the state with 0x30. The other two copies of the same block each
leave after their store:

| copy | ends with |
|---|---|
| state 5 | `movs r0, #0x0d ; bl 0x08034A8E` at 0x080324BE (store, then the tail): a `break` |
| state 47, task 1 still running | `movs r0, #0x0d ; bl 0x08034A8E` at 0x080340E0: an `else if` |
| state 47, task 1 finished | `strb` at 0x08033C94, then on into 0x08033C96 |

The `bl` to 0x08034A8E is agbcc's long branch, to the shared "store the state
and go to the tail" code.

## Trigger and reachability

All of these must hold:
* `*state == 47`;
* `data_03002720.flags[1] == 4`, that is, task 1 has finished;
* the panel's bit 9 is clear (otherwise: state 0x15);
* `field_a4`, `field_ae`, `field_ad` and `field_ac` are 0, and `reason` is
  neither 1 nor 2;
* `field_8b != 0`.

That is: task 1 ends with entries in `panel->choices` and with none of the
outcomes the ladder tests for.

By the code, this happens when a trip ends at a place without a mission or an
encounter and a location event falls on that arrival:
* If the place is the end of the trip, phase 2 of `func_080447B4` goes
  straight to phase 4, so state 47 finds task 1 finished with events pending.
* At a place on the way, phase 3 comes first, and the other half of state 47
  shows the events correctly.

This was read from the code, not played.

An entry is a location number. With bit 7 set, the event starts there
(state 16); without it, its time has run out (state 14). A location without
an event gets one by a random roll. The table at 0x08565416 gives at most 70
percent for one location, and less the more locations are calm.

State 13 shows each entry in turn:
* it plays sound 0xA3 and places the panel at the entry's slot;
* then, through state 0x35, it goes to state 14 or 16, which open message
  window kind 10 or 11 (`func_080359E4(0, 10 / 11)`);
* state 15 waits for the window, advances `field_910` and returns to 13.

The test of `flags[1]` says only that task 1 has finished: `flags[1]` is its
phase byte, state 46 installs it, and phase 4 is the phase `func_080447B4`
ends in. It gets there at the end of the trip, at the place where the player
stopped the trip with B, or at once if there is no path.

## Behaviour

Hand-built state, one pass per row (`repro.py`):
* the panel is locked, highlighted and visible, and not enabled, as state 46
  leaves it;
* 3 entries are pending;
* `data_030009E0` modes are 5;
* `field_910 = 7`;
* `data_0201F460-64` hold the sentinel 0xEE.

| section | state | ROM | BUGFIX |
|---|---|---|---|
| 1 | 47, task 1 finished, nothing selected, 3 pending, `field_aa` 0 | block, then state **0x30**, `modes[0]` = 1, `data_0201F460` = 5 | block, state **0x0D**, `modes[0]` 0, `data_0201F460` untouched |
| 2 | as 1, `field_aa` 2 | state 0x30, `modes[0]` 0, `data_0201F460` = 5 | state 0x0D |
| 3 | the ROM's passes 2 and 3 after section 1 | pass 2 (state 0x30): state 5; highlight and visible on; `func_080358B0(1)`: enabled, `modes[1]` = 6, show draw. Pass 3 (state 5): the block again, state 0x0D, `field_8b` still 3 | - |
| 4 | 47, task 1 finished, nothing selected, nothing pending | state 0x30, `modes[0]` = 1, `data_0201F460` = 5; no block | the same |
| 5 | 47, task 1 still running (phase 2), 3 pending | the other half's block, state 0x0D | the same |
| 6 | 5, panel enabled, 3 pending | state 5's block, state 0x0D | the same |

"Block" means the following, identical in both builds (sections 1-2, 5, 6):
* highlight, visible, locked and enabled are cleared;
* `panel->state` = 4 and `data_030009E0` modes = 6;
* `field_910` = 0, and `field_8b` is kept;
* the calls are `func_0804413C`, `func_08035844(0)` with its draw, then the
  common tail.

In section 1 the two builds differ only in the state, `modes` and
`data_0201F460`. After pass 3, the ROM's state equals the BUGFIX build's
after pass 1 in every field the case reads except two, which the plain
return set early: `modes[0]` = 1 and `data_0201F460` = 5.

## Impact

* **The entries are delayed, not lost.** `field_8b` and `panel->choices` are
  untouched. State 5's copy of the block starts the playback two passes
  late, in the emulated run. Afterwards, state 13 returns through 0x35 to
  state 47 (`data_0201F460 = 0x2F`). There, with `field_8b` now 0, the plain
  return runs, just as it does after the BUGFIX build's playback. This last
  step is read from the source, not emulated.
* **Extra effects before the playback, ROM only:**
  * **The panel flickers.** It is hidden (pass 1: highlight and visible
    off, `func_08035844(0)`), shown (pass 2: highlight and visible on,
    `func_080358B0(1)`), and hidden again (pass 3). The draws are stubbed,
    so what this looks like on screen was not observed.
  * **Song 12 may start early.** State 0x30 calls `func_081416DC(12)` when
    `slots[0].state != 0x4D` and `func_081417E8()`, the song playing, is not
    12. Here that happens before the entries instead of after them. The
    case's stub reports song 12 as playing, so it is not called.
  * **Two values are set early.** `modes[0]` = 1 (when `field_aa` is 0) and
    `data_0201F460` = 5 are set before the playback instead of after it.
    * State 13 rewrites `data_0201F460` (0x0E, 0x10 or 0x2F) before it is
      read again.
    * Within this function, `modes[0]` is read only by state 5, after the
      playback, where both builds have set it.
    * Readers of `MenuState+0xF3D` in other functions were not traced.
* **When state 5 waits.** State 5 checks `field_80`, `panel->state` bits 6
  and 7, the enabled bit and `field_8c` before its block. If one of these
  takes another path, the entries stay pending until a later pass of state
  5. In the emulated state, state 0x30 itself sets the enabled bit
  (`func_080358B0(1)`), so pass 3 reaches the block.

## Developer intent

The intended rule: if entries are pending, play them; otherwise take the
plain return to state 5. The evidence:
1. **The two other copies of the block leave after `*state = 0x0D`.** State
   5 ends with a `break` (0x080324BE). The other half of state 47 ends with
   an `else if ... else func_08037428();` (0x080340E0). All three copies
   make the same stores in the same order (sections 1, 5 and 6 compare
   them).
2. **The ROM's 0x0D store is dead.** On every path through it, the state is
   overwritten with 0x30 later in the same pass (the next state store, at
   0x08034A90). No one stores a state only to overwrite it before anything
   reads it.
3. **The plain return repeats one of the block's stores.** It clears
   `locked` (0x08033CB2-0x08033CBA), which the block has just cleared
   (0x08033C78-0x08033C84). That makes sense only if the two were
   alternatives, not a sequence.

The likely slip: the block was pasted from state 5, where it ends with a
`break`, into an `if` placed just before the plain-return code. The plain
return was meant as its `else`, as in the other half of the case. The
`break` (or the `else`) was lost.

## The fix

```c
                if (g_state_03002810->panel->field_8b != 0) {
                    ...
                    func_0804413C();
                    func_08035844(0);
                    *state = 0x0D;
#ifdef BUGFIX
                    break;
#endif
                }
                if (g_state_03002810->panel->field_aa == 0)
                    g_state_03002810->modes[0] = 1;
                ...
                *state = 0x30;
```

Why it is correct:
* The block now ends as state 5's copy does, so the playback starts on the
  first pass (section 1).
* With nothing pending, the plain return is unchanged (section 4).
* The other copies and every other path are unchanged (sections 5-6).
* The BUGFIX pass 1 equals the ROM's pass 3, minus the early `modes[0]` and
  `data_0201F460` (section 3).

The BUGFIX compile is 4 bytes longer (13,084 against 13,080 bytes) because of
the extra branch. Its .rodata is the same 20 bytes.

The source also has an unsequenced `x = ++x & 7` in states 24 and 27. No
well-defined form with the same bytes was found; the comment in the source
describes it. It is independent of this case: neither the bug nor `repro.py`
touches those states.

## Reproduction

```
python3 docs/bugs/0803197C/repro.py [path/to/baserom.bin]
```

What it does:
* Checks that the default build links to the ROM bytes [0x0803197C,
  0x08034C94) with .rodata at 0x08149998, and that both builds' .rodata
  equal the ROM's 20 bytes there.
* Checks the two state stores (0x08033C90-0x08033C94 and
  0x08033CC2 -> 0x08034A8E-0x08034A90) in the ROM.
* Runs `func_0804413C`, `func_08035844` and `func_080358B0` from the ROM.
* Stubs the draws, the common tail, the sound calls and
  `func_081417E8` (song 12 playing).
* Asserts that no other callee, `memcpy` or `__umodsi3` is reached.

The header of `repro.py` lists every memory field the case sets.
