# `func_08146BB0`: a palette cycle over a colour range that starts at 0 never ends

**Status: latent. No effect in the shipped game can trigger it.**

**Trigger.** An effect with `first` 0 and the direction flag (flag 2) set. The loop `for (index = last; index >= first; index--)` has an
unsigned index, so its test at `0x08146BF6`-`0x08146BF8` is always true.

**Impact.** None in the shipped game. 61 script commands create this effect, 51 of them with the direction flag, and the lowest first
colour is 0x61. If a script did start at colour 0, the game would hang or crash in the first frame of the effect.

**Fix.** With `BUGFIX` defined, the loop runs while `index > first`. The default build matches the ROM.

**Reproduction.** `func_08146864` has the same loop and is fed by the same scripts, so one script covers both functions:

```
python3 docs/bugs/08146864/repro.py baserom.bin
```

Part 2 is this function's trigger; parts 3 to 5 cover both. The full case is in [`docs/bugs/08146864`](../08146864/README.md).
