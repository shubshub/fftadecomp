# func_0809CAF4: the camera starts following in the wrong direction

**Status: reachable.** When the view starts moving towards the object it
follows, its first heading is made from the signs of the distances only. If
the object is below the view, or diagonally down-right, down-left or up-right
of it, the view sets off in the wrong direction and curves back. `repro.py`
shows this with the ROM's own bytes. How often it is noticeable in play has
not been measured (see Impact).

## The bug

`func_0809CAF4` moves the view one step towards an object. `func_0809D7E4`
(`src/0809D7E4.c`) sets up its state, `data_0200F740`. The function:

* projects the object's position to the screen and adds the two offsets;
* takes `dx` and `dy`, the differences from the view's position, in whole
  pixels;
* returns 0 if the larger of `|dx|` and `|dy|` is at most 1;
* on the first step (bit 0 of the flags clear) sets the motion's heading and
  its 24.8 position from the view;
* sets the speed and the turning rate, and steps the motion with
  `func_08007AD0`.

The heading is taken from `dx >> 8` and `dy >> 8`:

```
0809CBB0  lsls r0, r7, #0x10 ; asrs r0, r0, #0x18   ; (s16)dx >> 8
0809CBB4  asrs r1, r2, #0x18                        ; r2 = dy << 16: (s16)dy >> 8
0809CBB6  bl   func_08141860                        ; BIOS ArcTan2 (svc 0x0A)
0809CBBA  lsls r0, r0, #0x10 ; lsrs r0, r0, #0x18 ; str r0, [r4, #0x14]
```

`dx` and `dy` are whole pixels, so for any distance below 256 the shift leaves
only the sign: 0, or -1 for a negative value. ArcTan2 then has four possible
inputs.

## Trigger

The bit is clear after `func_0809D7E4`, and the function clears it again when
the view arrives (0x0809CB8C-0x0809CB96). So every follow that starts more
than one pixel from its object uses this heading. It is wrong unless the
object is exactly right, left or up, or diagonally up-left.

Both users are in the code that walks a unit along a path. `func_08092784`
(set-up at 0x080967B6, step at 0x08096890) and `func_080BAEE8` (0x080BB072 and
0x080BB09E) set the state up with the walking unit, divisor 16 and offsets
(-120, -86), and call `func_0809CAF4` until it and the walk are done.

## Behaviour against correct behaviour

First headings on the 256-step circle (0 = right, 64 = down), object 40 px
away:

| object from the view | ArcTan2 input in the ROM | ROM | correct |
|---|---|---|---|
| right | (0, 0) | 0 | 0 |
| down-right | (0, 0) | 0 | 32 |
| down | (0, 0) | 0 | 64 |
| down-left | (-1, 0) | 128 | 96 |
| left | (-1, 0) | 128 | 128 |
| up-left | (-1, -1) | 160 | 160 |
| up | (0, -1) | 192 | 192 |
| up-right | (0, -1) | 192 | 224 |

`func_08007AD0` turns the heading towards the object on every step, but only by
`turn_percent` of the error. From 8 pixels on that is 10
(0x0809CC12-0x0809CC14); closer, it is `100 - distance * 100 / 8`, at least 10.

With the object 40 px straight down and standing still:

* ROM: the view moves right first, to (102, 80), (104, 81), (107, 82) from
  (100, 80). It gets 18 px off the straight line and needs 43 steps.
* Fixed: it moves straight down and needs 29 steps.

With the object 3 px straight down, the ROM's path differs from the correct
one by one pixel and takes one step more.

## Impact

The view takes a curved path, and it can arrive later. Both callers wait for
the view before they end the walk (`src/08092784.c`, `src/080BAEE8.c`), so a
late arrival can also hold up the unit's turn by those steps. The view still
arrived in every case that was run.

The size of the detour grows with the distance at the start. If the view is
already centred on the unit when it starts to walk, the first distance is a few
pixels and the error is about one pixel. Whether a longer first distance
happens in play has not been checked in a running game.

## Developer intent

The intent was that the first heading points at the object, as the later steps
steer it there.

The most likely mistake is a copied `>> 8`. The two related functions take
their differences from fixed-point positions with 8 fraction bits, and there
the shift is right:

* `func_08007AD0` (`src/08007AD0.c`) passes
  `(target_x - current_x) >> 8` and the same for y;
* `func_080922CC` (`src/080922CC.c`), the set-up of the other camera motion,
  passes `dx >> 8` and `dy >> 8` of 8.8 values (made absolute, which is that
  function's own bug, `docs/bugs/080922CC/`).

Here the differences are taken from the pixel values `x` and `y`, before the
conversion to fixed point. The correct shift by 8 of the ArcTan2 result, from
a 16-bit angle to 256 steps, is present as well (0x0809CBBC).

## The fix

```c
#ifdef BUGFIX
        data_0200F740.motion.angle = func_08141860(dx, dy) >> 8;
#else
        data_0200F740.motion.angle = func_08141860(dx >> 8, dy >> 8) >> 8;
#endif
```

The pixel differences are already the vector to the object, and ArcTan2 needs
only their ratio and signs. The default build is unchanged: its 328 bytes equal
the ROM's.

## Reproduction

```
python3 docs/bugs/0809CAF4/repro.py [path/to/baserom.bin]
```

`repro.py` links the default build at 0x0809CAF4 and requires it to equal the
ROM's 328 bytes. It then runs the ROM bytes and the `-DBUGFIX` build from the
same states, step by step until they arrive, and checks the headings, the
paths and the step counts above. It also checks six starts where both agree:
right, left, up and up-left at 40 px, and right and left at 3 px.

Stubs: BIOS ArcTan2, modelled as `round(atan2(y, x) * 0x8000 / pi)`, and
`func_0801E5E0`, which records the view's position. The projection, the motion
stepper, the sine and cosine readers and the divide run from the ROM. It needs
unicorn and the repository toolchain (see the docstring).
