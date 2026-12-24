# `func_08146864` and `func_08146BB0`: a palette cycle over a colour range that starts at 0 never ends

**Status: latent. No effect in the shipped game can trigger it.** Both functions have the same loop, and the same scripts feed both,
so this case covers both.

## The bug

Each function moves the colours `first` to `last` one place towards `last` when its direction flag (flag 2) is set:

```c
for (index = last; index >= first; index--)     /* u16 index */
    color[index] = color[index - 1];
```

`index` is unsigned. With `first` 0 the test is always true: after colour 0 the index becomes 0xFFFF and the loop goes on. The test is
`cmp` / `bhs` at `0x0814697A`-`0x0814697C` in `func_08146864`, and at `0x08146BF6`-`0x08146BF8` in `func_08146BB0`.

The other direction (`index <= last`, counting up) always ends, because `last` is limited to 511.

## Trigger and reachability

The trigger is an effect with `first` 0 and the direction flag set. **Not reachable with the shipped data.** The scans cover the
whole ROM; `repro.py` repeats the ones marked (r).

* **Who creates the effects.** `func_08146864` is effect handler 2, created only by `func_08146FB8`; `func_08146BB0` is handler 4, created
  only by `func_08147068` (r). Each has one caller, `func_08147FD8` and `func_08148034`, which pass `first` on unchanged (r).
* **Fixed calls.** Two calls of `func_08147FD8`, in `func_0801D2B8`, pass the constants 0xA2 and 0xA9.
* **Palette scripts.** All other effects come from `func_080D4038`, commands 10 and 11 of a palette script. `first` is the script's first
  colour: byte 0 of its header, plus 0x100 if bit 1 of byte 1 is set.
* **Which scripts exist.** Scripts are started by 311 calls of `func_080D4704`, `func_080D4724` and `func_080D4870` (r). Every one passes a
  constant address or an entry of a constant table, and all of these addresses lie from `0x08948450` to `0x0894D598`. All 311 calls were
  resolved for this.
* **Their first colours.** The ROM holds pointers to 279 addresses in a somewhat wider area, `0x08948000` to `0x0894D7FF`. Read as scripts,
  only one of them has first colour 0: `0x0894BDC8`, and its only command is a fade, command 4 (r).
* **Effects in question.** 81 script commands create one of the two effects, 65 of them with the direction flag. The lowest first colour
  is 0x61 (r).
* **Changes while a script runs.** Only two functions write a running script's first colour, found by following every call of
  `func_08005BFC`, which returns a task's data. `func_080D47C8` has 3 calls (r), which write 0x72 to 0x77 (`func_080E76A4`), 0x100 and
  0x1D0 (`func_08110888`). `func_080D47DC` has 7 calls (r) and changes only the palette bank, so it gives 0 only for a first colour that
  is a multiple of 16; no script with command 10 or 11 has one (r).
* **Overlapping effects.** When a new effect overlaps a running one, `func_08146DC8` can move `first` up to the colour after the new
  range, which is never 0.

## Behaviour

Colours 0 to 13 with the direction flag set, from `repro.py`:

| | original | correct |
|---|---|---|
| index after passes 13, 14, 15 | 0, 0xFFFF, 0xFFFE | the loop ends |
| after 65,536 more passes | the same values again: it never returns | |
| memory | IWRAM repeats every 32 KB, so the pass over all indexes overwrites all of it, with the interrupt vector at `0x03007FFC` | only colours 0 to 13 change |

## Impact

None in the shipped game. If a script did this, the game would hang or crash in the first frame of the effect. That is what the
emulated CPU shows; it was not tried on a console.

## Developer intent

The function rotates a range by one place: it saves the colour that leaves, moves the others, and stores the saved one at the other end.

Both directions make one pass more than the rotation needs. The last pass copies the colour just outside the range, and the final store then
replaces it. The two loops are mirror images, `<= last` and `>= first`. Most likely the author wrote one from the other and did not
see that an unsigned index can never go below 0. The extra pass does no harm as long as `first` is above 0, and every cycle in the
game works on sprite or background colours from 0x61 up, or on 0xA2 to 0xAF, so testing could not show it. This is read from the
code; nothing records the reason.

## The fix

```c
#ifdef BUGFIX
for (index = last; index > first; index--)
#else
for (index = last; index >= first; index--)
#endif
```

It leaves out the extra pass. The final store writes the colour at `first` in any case, so for every `first` above 0 the result is
the same. The default build is unchanged and matches the ROM byte for byte.

## Reproduction

`repro.py` links the default builds and requires them to equal your ROM, then runs the ROM's code, the `-DBUGFIX` builds and an independent
model (a list rotation):

1. and 2. the trigger, for each function, followed for a full lap of the index;
3. the scans marked (r) above;
4. each of the 81 effects of the game, created by the ROM's own script command and run to its end: ROM, BUGFIX and model agree;
5. 400 seeded random states with `first` above 0: all three agree.

```
$ python3 docs/bugs/08146864/repro.py baserom.bin
source src/08146864.c: default build == ROM bytes [08146864, 08146BAE)
source src/08146BB0.c: default build == ROM bytes [08146BB0, 08146C8C)

1. Trigger, func_08146864: colours 0 to 13, direction flag set.
  [ok] ROM returned: False
  [ok] ROM index after passes 1, 12, 13, 14, 15: [12, 1, 0, 65535, 65534]
  [ok] ROM index one lap of 65,536 passes later: [12, 1, 0, 65535, 65534]
  [ok] ROM first colour it compares with, still: 0
  [ok] ROM interrupt vector at 0x03007FFC overwritten: True
  [ok] BUGFIX returns and equals the model: True

2. Trigger, func_08146BB0: colours 0 to 13, direction flag set.
  [ok] ROM returned: False
  [ok] ROM index after passes 1, 12, 13, 14, 15: [12, 1, 0, 65535, 65534]
  [ok] ROM index one lap of 65,536 passes later: [12, 1, 0, 65535, 65534]
  [ok] ROM first colour it compares with, still: 0
  [ok] ROM interrupt vector at 0x03007FFC overwritten: True
  [ok] BUGFIX returns and equals the model: True

3. The game's palette scripts.
  [ok] handlers 2 and 4 of the effect table: ['0x8146864', '0x8146bb0']
  [ok] calls that create handler 2: ['0x8148024']
  [ok] calls of its caller: ['0x801d458', '0x801d468', '0x80d41f2']
  [ok] calls that create handler 4: ['0x8148072']
  [ok] calls of its caller: ['0x80d4214']
  [ok] calls that start a script: [259, 49, 3]
  [ok] calls that change a script's first colour: [3, 7]
  [ok] ROM words that point to a script or into the data around them: 279
  [ok] those that give first colour 0, with their commands: {'0x894bdc8': [4]}
  [ok] command 10 (func_08146864): uses, scripts, with the direction flag, lowest first colour: (20, 12, 14, '0x61')
  [ok] command 11 (func_08146BB0): uses, scripts, with the direction flag, lowest first colour: (61, 38, 51, '0x61')
  [ok] their first colours that are a multiple of 16 (a change of bank could make those 0): []

4. Each of these effects, created by the ROM's func_080D4038 and run to its end.
  [ok] effects made as this file's effect() makes them: 81
  [ok] ROM == BUGFIX, over the whole effect: 81
  [ok] ROM == model, over the whole effect: 81

5. 400 seeded random states (first colour 1 to 511, both directions):
  [ok] ROM == BUGFIX: 400
  [ok] ROM == model: 400

all assertions hold
```
