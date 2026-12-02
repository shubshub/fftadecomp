# 0x08130454 - equipped-weapon damage estimate: bytes identical, parked (a zero made for the purpose) (140 bytes)

`s16 func_08130454(void *source, void *target, s32 percent)`:
1. It returns 0 when `func_08130868(source, target)` is nonzero.
2. Otherwise `func_0812F0D8` fills `u16 entries[2]` with the source's equipped weapons.
3. `func_0812FE38(source, target, 0, entries[0], 0, 2, 0)` gives a value for the first weapon.
4. That value is scaled by `base * (percent + 100) / 1000`, where `base` is `func_080C7EA4(source, 0x26) * 4 + 10` when `percent` is nonzero, and 10 otherwise.
5. The result is clamped to -999..999.

`08130454.c` (SHA-256 `c0903c4ed1ef6c5523bdbbb1f27d06611a76f4a0fb732c77bf8b3499a4111c54`) compiles byte-identical to `[0x08130454, 0x081304E0)`: 60 of 60 instructions, 140 of 140 bytes. `plausible.py --strict` exits 0.

The kit verifies it since shubshub/fftadecomp-kit#669: a plain `/` whose owner hands a local to a callee now reaches the division leaf retry. It needs one store-bound row in `config/store_bound_premises.json`: callee `0x0812E4F4` stores at `0x0812E540` at most twice per call, reached through `0x0812F0D8` and `0x0812E55C`. With that row, `match.py` gives `MATCH - byte identical` and `source  plausible`.

It is parked because of its source, not the kit.

## The device

After the early return, the ROM sets `r4` to zero at 0x0813046C (`movs r4, #0`), before the call to `func_0812F0D8` at 0x08130472. It stores that register as the fifth and seventh arguments of `func_0812FE38` at 0x0813047C and 0x08130480, and then `func_0812FE38`'s result replaces it at 0x0813048C. The fifth and seventh parameters of `func_0812FE38` are `option` (u16) and `kind` (u8). The other caller, `src/0813054C.c`, passes literal zeros for both.

Literal zeros alone do not give these bytes: the compiler materialises them after the call. The identical spellings each hold the zero in a variable set after the early return, and every one of them makes a zero for the purpose:
* `value = 0;` (`value` is dead, because the call's result replaces it before any read), with literal zeros in the call. This is the parked text.
* `value = 0;` passed as the fifth and seventh arguments (`func_0812FE38(source, target, 0, equip, value, mode, value)`). The variable is passed only to carry the zero.

AGENTS.md ("Does not ship") rules out a spare temporary and a dead initialiser, so neither ships.

## What was tried

Each spelling was compiled with the fixed recipe and compared with the ROM. "NEAR" means the same size or close, with a few instructions moved.

| spelling | result |
|---|---|
| literal zeros, no `value = 0;` | NEAR, 7 instructions differ: the zero is made after the call |
| `value = 0;` as a declaration initialiser | NEAR, 8 differ: `movs r4, #0` before the call to `func_08130868`, ahead of the early return |
| `value = 0;` read as the early return's result (`if (...) return value;`) | NEAR, 8 differ, as above |
| one exit, with `value = 0` as the result when the check refuses (the declaration initialiser or an assignment before the test, with and without the `equip`, `mode` and `scale` locals) | NEAR, 4-16 differ, 132-136 bytes: the zero is set before the check, and the early return shares the epilogue |
| `value = 0;` after the early return, literal zeros, with a `product` local for `base * value` | NEAR, 2 differ (store order) |
| `value = 0;` after the early return, literal zeros, no `product` local | IDENTICAL, with a dead store |
| `value` passed as the fifth and seventh arguments | IDENTICAL, with a spare temporary |
| `equip` or `mode` written inline in the call | NEAR, 2-3 differ |
| a `FirstWeapon(source)` helper in place of `entries[0]` | IDENTICAL only with the same dead `value = 0;` |

No spelling in which the zero has a meaning of its own (a default result, or a named option or kind) compiles identical. The ROM's order shows that the zero is set after the check and is read only as the two arguments.

## Status

Parked. Its store-bound row stays out of `config/store_bound_premises.json` until a source with an honest zero is found.

Retry this with any reading of `func_0812FE38`'s `option` and `kind` that gives a variable with a meaning, set to zero after the check.
