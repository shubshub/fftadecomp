# func_0808FA98: the "no unit" camera fallback tests the wrong pointer

**Status: latent. No in-game trigger has been found.** When the banner of a
battle notice starts, it pans the camera to a unit. It has a fallback for
"no unit", but that fallback tests the banner's own state pointer, which is
never NULL. So the fallback is dead code.

If the unit lookup ever returns NULL, the ROM reads the unit's position
through the NULL pointer. `repro.py` shows this with the ROM's own bytes:
the ROM's own unit lookup runs on an empty unit list and returns NULL.
* The ROM then pans the camera to open-bus garbage.
* The BUGFIX build centres the camera on the notice owner's tile instead.

## The bug

`func_0808FA98(object, first, second)` drives the banner in phases.
Phase 0:
* frees the old resource;
* sets up the per-line blend;
* asks `func_0809966C(func_08096D7C())` for a unit to centre on;
* starts a camera pan with `func_08096F3C(x, y, z)`, where y is the height.

```
0808FD5C  bl   func_08096D7C           ; *data_0200F4B0, the battle
0808FD60  bl   func_0809966C           ; unit (NULL if the list is empty)
0808FD64  adds r2, r0, #0              ; r2 = unit
0808FD66  cmp  r6, #0                  ; r6 = state          <- BUG: should test r2
0808FD68  bne  0x0808FD96
0808FD6A  movs r5, #0xb3 ; lsls r5, #2 ; ldr r0, [r5]   ; dead: state->owner from absolute 0x2CC
0808FD70  ...  func_0801CC18(pos->x, pos->z) ; func_08096F3C(x*32+16, h<<4, z*32+16)
0808FD96  movs r4, #8 ; ldrsh r0, [r2, r4]     ; unit->x       (no NULL test)
0808FD9A  movs r5, #0xa ; ldrsh r1, [r2, r5]   ; unit->y (height)
0808FD9E  movs r7, #0xc ; ldrsh r2, [r2, r7]   ; unit->z
0808FDA2  bl   func_08096F3C
```

`state` (r6) is the banner's own object. The function has already stored
through it many times by this point, so the branch to the unit arm is always
taken. The compiler knows that `state` is 0 inside the fallback, so it even
folds `state->owner` (offset 0x2CC) to a load from the absolute address
0x2CC. The fallback can never run, and a NULL unit is read through.

`func_08096F3C` passes its arguments to `func_080922CC(data_0200F4C0, x,
y, z, -120, -86, 4, 100)`, which sets up the pan (see
`docs/bugs/080922CC/`).

## Trigger and reachability

**When the lookup returns NULL.** `func_0809966C(battle)` works like this:
* It allocates 13 pointer slots and zero-fills them.
* `func_08099D34` copies into them the values of the list at `battle +
  0x18` (walked by `func_080C7CC0`).
* It returns the first entry whose actor has flag 0x4000 at +0x28
  (`func_080C82B8`). If none has the flag, it returns `entries[0]`.

So it returns NULL only when the list is empty. The same list feeds the AI's
13-unit candidate table (`func_08099D34` calls at 0x080C1F36, 0x080C2008 and
0x080C206C in `func_080C1EB4`). It is the battle's unit list.

**The caller.** `func_0808FA98` is called only from `func_08092784`, at
0x08092EC0. `func_08092784` runs from `func_08096E78` (bl at 0x08096EA0), a
per-frame task callback. `func_08123D50` and `func_08123E00` install that
callback (eight literals between 0x08123DF0 and 0x0812422C). An empty unit
list while such a notice starts is not known to happen: battles always have
units on the field. So the bug is latent.

## Behaviour

| | ROM | BUGFIX |
|---|---|---|
| unit list empty, open bus 0xE3A02004 | reads 0x8, 0xA, 0xC (BIOS page); `func_08096F3C(8196, -7264, 8196)` | `func_0801CC18(5, 7)`; `func_08096F3C(176, 48, 240)` |
| unit list empty, open bus 0xE55EC002 | the same reads; `func_08096F3C(-16382, -6818, -16382)` | the same as above |
| two units, the second with flag 0x4000, at (300, 24, 400) | `func_08096F3C(300, 24, 400)` | the same |
| one unit without the flag at (100, 8, 200) | `func_08096F3C(100, 8, 200)` | the same |

Owner tile (5, 7) and tile height 3 are the repro's values.
* **The open-bus values.** On the GBA, code running outside the BIOS reads
  the BIOS page as the last BIOS opcode fetched (GBATEK, "GBA Unpredictable
  Things"). That is 0xE3A02004 after a SWI returns and 0xE55EC002 after an
  IRQ returns. The halfwords at 0x8, 0xA and 0xC are halves of that word.
* **Everything else is the same.** In every state the banner's state after
  phase 0 is byte-identical in both builds: the next phase is 1, and the 160
  blend lines are reset. Only the camera target differs.

## Impact

None is known, because no trigger is known. If it were triggered:
* **No crash.** The GBA has no memory protection, and the BIOS page is
  readable (as open bus), so nothing faults.
* **The camera pans to a point far off the map.** The x and y of the target
  are 8196 or -16382, but a map tile is 32 units (see below). The game would
  start a pan to that point.
* **The banner waits for the pan.** Phase 1 waits for the pan to end
  (`func_08096F7C`) before the banner appears.

How long that pan takes and what the screen shows were not modelled.

## Developer intent

The fallback is clearly meant for "no unit":
* It centres on the notice owner's tile instead of a unit.
* Its formula is the game's standard way to point the camera at a tile:
  `(x << 5) + 16`, `func_0801CC18(x, z) << 4`, `(z << 5) + 16`. The same
  sequence appears before the `func_08096F3C` call at 0x080B6C8A-0x080B6CA8.
  A unit's position is in the same units: `func_08096F8C` turns a unit's +8
  and +0xC into tiles with `lsls #0x13; asrs #0x18` (x / 32).
* The unit arm is the other standard form. The `ldrsh +8/+0xA/+0xC` then
  `bl func_08096F3C` sequence also appears at 0x0809BDA2, 0x080A69AC and
  0x080C6F62.

Testing `state`, the function's own object, has no purpose here. The
condition meant `unit`. Both are pointers in scope at that point, and this is
a one-identifier slip. The developer wrote the empty-case handling but tested
the wrong variable.

## The fix

```c
#ifdef BUGFIX
        if (!unit) {
#else
        if (!state) {
#endif
```

With a unit, the code is unchanged (rows 3-4 of the behaviour table, repro
cases 3-4). Without one, the camera centres on the owner's tile through the
fallback the code already contains.

## Reproduction

```
python3 docs/bugs/0808FA98/repro.py [path/to/baserom.bin]
```

What it does:
* Checks that the default build links to the ROM bytes, and checks the two
  instructions at 0x0808FD64-0x0808FD66.
* Runs these unchanged from the ROM: `func_08096D7C`, `func_0809966C` and
  its whole list walk.
* Stubs the allocator and free, the IWRAM fill callback, the blend setup,
  the map height and the camera pan. The pan's arguments are what the case
  compares.

It needs unicorn and the toolchain; see the header of `repro.py`.
