# func_080C2314: an absorbed Attack that overheals is scored as damage

**Status: reachable. The AI's action evaluation hits it whenever it weighs
an Attack that the target absorbs for more than the HP the target is
missing.** `repro.py` runs the ROM's own bytes on that state.
* The ROM reports the heal as damage: kind 0x15 and a positive total.
* The BUGFIX build reports healing: kind 0x26 and the negated total.

The game state it needs is ordinary: a weapon element the target absorbs,
and a target that is not at full HP. I have not recorded the AI acting on
the wrong score in a running game (see "Impact").

## The bug

`func_080C2314(source, target, action, equipment, kinds, total, raw, flags,
mode)` predicts what an action would do to a target. It is the worker of
`func_080C2618`, which fills one entry of the AI's candidate table (see
"Trigger"). The sign convention is the game's own: a positive value is
damage and a negative value is healing.
* `func_0812FE38`'s element switch negates the damage when the target
  absorbs the element (affinity 3, `rsbs r5, r5, #0` at 0x0813004A). Its
  other arms are x1.5 for affinity 0, 0 for 2 and half for 4.
* The kind table `data_083A87B0` (12-byte rows) gives kind 0x15 sign +1 and
  kind 0x26 sign -1 (byte +8: 0x01 and 0xFF). Both have mode 1 (byte +4), the
  HP mode.

For action 0 (Attack), the function clamps the predicted change so that it
never takes HP below 0 or above the maximum. `func_080C7EA4` selector 0x13
is HP (u16 at record+0x18) and 0x14 is max HP (record+0x1A):

```
080C2390  strh r7, [r3]                 ; *raw = value
080C2392  bl   func_080C7EA4(target, 0x13)
080C239C  subs r5, r5, value            ; remaining = hp - value
080C23A6  bl   func_080C7EA4(target, 0x14)
080C23AA  cmp  r5, r0
080C23AC  bls  0x080C23C6               ; (u32)remaining <= max: keep value
080C23B2  bl   func_080C7EA4(target, 0x14)
080C23BC  bl   func_080C7EA4(target, 0x13)
080C23C0  subs r4, r4, r0               ; value = max - hp      <- BUG
080C23C6  cmp  r5, #0
080C23C8  bge  0x080C23D6
080C23CE  bl   func_080C7EA4(target, 0x13) ; remaining < 0: value = hp
080C23DA  value == 0: return 0
080C23E0  ble  0x080C23FC               ; value < 0: healing arm
080C23E2  kinds[0] = 0x15; value += chance; *raw += chance
080C23FC  kinds[0] = 0x26; value -= chance; *raw -= chance
080C2414  *total = value; return 1
```

The unsigned compare catches both ends:
* **Overkill** (`remaining < 0`). The faulty line runs, but `remaining < 0`
  then replaces its result with `hp`, so it does no harm.
* **Overheal** (`remaining > max`). Its result stands. The heal should be
  clamped to `-(max - hp)`, the HP that can actually be restored. The ROM
  stores `max - hp`: the right size with the sign of damage.

## Trigger and how often it happens in play

**The call chain.** All of these are BL calls. No function pointer to any of
these functions exists in the ROM.

| function | called from | role |
|---|---|---|
| `func_080C2314` | `func_080C2618`, 0x080C266E | predicts one action on one target |
| `func_080C2618` | `func_080C26EC`, 0x080C2816 | fills one candidate `Result` |
| `func_080C26EC` | `func_080C286C`, 0x080C28C4 and 0x080C290C | adds a target's candidate to the table |
| `func_080C286C` | `func_080C47FC`, 0x080C47FE (a 14-byte wrapper) | steps through the table |
| `func_080C47FC` | `func_080C045C`, 0x080C0752 | the state machine that also runs the ranking `func_080C2940` (0x080C077C, 0x080C078A) |

The table, at +0x2968 of the evaluation state (`func_080C4830` lists its
units), holds up to 13 units.
Each unit gets up to 40 candidate `Result`s of 0x14 bytes: the kinds at +4,
the count at +0xA, `total` at +0xC and `raw` at +0xE (`src/080C2618.c`,
`src/080C26EC.c`). The ranking `func_080C2940` orders each unit's
candidates. It reads `total` at +0xC (for example `ldrsh` at 0x080C2D42 and
0x080C2D50, with sign tests at 0x080C2DBA-0x080C2DC2), reads each kind's
mode through `func_08133970`, and breaks ties with `func_08002804`, the
game's LCG random number generator.

**The state.** Four conditions together trigger the bug:
* action 0 (Attack);
* the source is not the target, and the target is not KO'd (`func_080C8280`);
* `func_08130200` returns a heal: the target absorbs the weapon's element;
* the heal is larger than `max HP - HP`.

A target at full HP gives `max - hp = 0`. The function then returns 0 with
either code. So the bug needs a damaged unit that absorbs the attacker's
weapon element, and an absorbed amount larger than its missing HP.

## Behaviour

`repro.py` section 1 uses a target with 50/100 HP, an Attack it absorbs for
80 and hit chance 95:

| | ROM | BUGFIX (and the intended rule) |
|---|---|---|
| predicted HP change | +50 (`max - hp`) | -50 (`hp - max`) |
| `kinds[0]` | 0x15 (HP damage) | 0x26 (HP healing) |
| `*total` | 145 = 50 + 95 | -145 = -50 - 95 |
| `*raw` | 15 = -80 + 95 | -175 = -80 - 95 |
| returns | 1 | 1 |

The intended rule is that the effect equals the HP change the attack really
makes: `hp - clamp(hp - value, 0, max)`. `repro.py` checks it in every
section. The ROM agrees with it everywhere except the overheal. Sections 2-5
agree in both builds:
* a heal within the missing HP: kind 0x26, total -125;
* ordinary damage: kind 0x15, total 125;
* overkill: the faulty line runs and is overridden, kind 0x15, total 145;
* an absorb at full HP: returns 0.

## Impact

Each overhealing Attack goes into the AI's candidate table as an HP-damage
action. Its `total` is positive and equals the target's missing HP plus the
hit chance. It should be HP healing with a negative `total`. In the table:
* A unit's candidates are ranked by the sign and size of `total` and by the
  modes of their kinds (`func_080C2940`). The absorbed Attack therefore
  competes as a damaging attack.
* The more HP the target is missing (as long as the absorbed amount is still
  larger), the larger the fake damage.
* `func_080C26EC` can also filter candidates by the sign of `total` (a
  positive filter keeps damage, a negative one keeps healing). Its only
  caller passes 0 (`movs r3, #0` at 0x080C28C2 and 0x080C290A), so no
  candidate is dropped by this in the shipped game.

The likely visible effect is a computer-controlled unit choosing to Attack a
unit that absorbs its weapon element, because it predicts damage. The attack
then heals that unit to full HP. How much the wrong score changes the final
choice depends on the rest of `func_080C2940` and `func_080C045C`, which
were not traced to the end. The case shows the wrong score, not a recorded
in-game decision.

## Developer intent

The clamp is meant to cap the predicted change at what the target's HP
allows, in both directions:
* The overkill arm writes `value = hp`: the change that takes HP to 0,
  expressed as `hp - 0`.
* By symmetry the overheal arm should express the change that takes HP to
  max: `hp - max`.

The function's own effect loop, for actions other than Attack, uses the same
sign rule. In case 1 of its switch on `func_0812F358()`, the arm that stores
the HP kinds, `value < 0` stores kind 0x26 and `value > 0` stores kind 0x15.
Case 2 does the same with the mode-2 kinds 9 and 8.

The likely slip is writing the *amount* of the heal, `max - hp`, which is the
natural quantity to think of as "how much it can heal". The developer forgot
that a heal is negative in this convention. The operands of the subtraction
are simply in the wrong order.

## The fix

```c
        if ((u32)remaining > (u32)func_080C7EA4(target, 0x14))
#ifdef BUGFIX
            value = func_080C7EA4(target, 0x13) - func_080C7EA4(target, 0x14);
#else
            value = func_080C7EA4(target, 0x14) - func_080C7EA4(target, 0x13);
#endif
```

`hp - max` is negative for an overheal, so the healing arm stores kind 0x26
and `total = (hp - max) - chance`. For an overkill the `remaining < 0` test
still replaces the value with `hp`, as in the ROM. Every state other than
the overheal behaves exactly as before (sections 2-5).

## Reproduction

```
python3 docs/bugs/080C2314/repro.py [path/to/baserom.bin]
```

What it does:
* Checks that the default build links to the ROM bytes.
* Runs `func_080C7EA4` and `func_080C8280` from the ROM on a real target
  record.
* Stubs the hit chance (`func_0812E0BC`) and the predicted HP change
  (`func_08130200`). It asserts that the change is requested as
  `func_08130200(source, target, 0, equipment, 0, 2)` and that no callee of
  the non-Attack path is reached.

It needs unicorn and the toolchain; see the header of `repro.py`.
