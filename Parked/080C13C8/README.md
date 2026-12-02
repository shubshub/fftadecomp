# 0x080C13C8 - weapon-count job check: bytes identical, parked (a type chosen for the allocator) (110 bytes)

`u8 func_080C13C8(Object080C13C8 *object)`:
1. `func_0812F0CC(object, local)` stores the unit's equipped weapons in `u16 local[2]` and returns how many it
   stored, kept as `mode`.
2. It returns 0 when `func_080CD50C(object)` is 8 and the count is 2, or when the count is 1.
3. Otherwise it returns the byte at `+0x105` when that byte is nonzero and the random number generator's result
   modulo 101 is at most 30, then the byte at `+0x107` when that is nonzero, and 0 otherwise.

`080C13C8.c` (SHA-256 `1220c6f649d8abf90ae5b855fa1254a3ed3c48287c5ff2b41891ea022fb2e3ae`) compiles byte-identical to
`[0x080C13C8, 0x080C1436)`: 110 of 110 bytes. `plausible.py --strict` exits 0.

The kit verifies it once the division leaf retry takes a plain runtime branch's stack-alias refusal. It needs one
store-bound row in `config/store_bound_premises.json`: callee `0x0812E4F4` stores at `0x0812E540` at most twice per
call, reached through `0x0812F0CC` from the call at `0x080C13D0`. It is the same bound as the three rows already
there. With that row, `match.py` gives `MATCH - byte identical` and `source  plausible`.

It is parked because of its source, not the kit.

## The device

The ROM narrows `func_0812F0CC`'s result with `lsls r0, r0, #24` and `lsrs r5, r0, #24` at 0x080C13D4-0x080C13D6.
That is a zero-extension. It then tests the value only for equality: `cmp r5, #2` at 0x080C13E6 and `cmp r5, #1` at
0x080C13EA, each followed by `beq`. No instruction sign-extends it, and no signed branch tests it.
`func_0812F0CC` returns `func_0812E4F4`'s `u32` count unchanged (`src/0812F0CC.c`, `src/0812E4F4.c`). So the ROM
shows an 8-bit count and nothing about its sign.

`s8 mode` and `u8 mode` compile to the same instructions except the registers. With `s8`, the compiler keeps the
object pointer in `r4` and the count in `r5`, as the ROM does. With `u8`, it swaps them. Nothing in the ROM selects
`s8`. The signedness is therefore a type chosen for where the allocator then puts the value, which AGENTS.md
("Does not ship") rules out.

## What was tried

Each spelling was compiled with the fixed recipe and compared with the ROM. "NEAR" means the same size, with a few
instructions changed.

| spelling | result |
|---|---|
| `s8 mode` (the parked text) | IDENTICAL |
| `u8 mode`: as a declaration initialiser; assigned after `u8 mode; u8 kind;` in either declaration order; with `local` declared after them; with the kind call in the condition; with the kind test nested; in the comma form `kind = (mode = ..., func_080CD50C(object))` | NEAR, 9 instructions differ: `r4` and `r5` swapped |
| `u16 mode` | NEAR, 10 differ: a 16-bit narrowing, and `r4` and `r5` swapped |
| `s16 mode` | NEAR, 2 differ: `lsls`/`lsrs #16` where the ROM has `#24`; registers as in the ROM |
| `int mode` or `u32 mode` | DIFFERENT, 106 bytes: no narrowing, and `r4` and `r5` swapped |
| the two count tests joined, `(kind == 8 && mode == 2) \|\| mode == 1`, with `s8` or `u8` | DIFFERENT, 35 differ: the tests are reordered |
| the earlier parked text (`u16 equipment[5]`, `u8 count`) | 99 of 110 bytes identical: a 12-byte frame, and `r4` and `r5` swapped |

Only the signed types give the ROM's registers, and of those, only `s8` gives its 8-bit narrowing.

## Status

Parked. Its store-bound row stays out of `config/store_bound_premises.json` until a source whose type has evidence
is found. The reviewed row:

```json
{
  "0x080C13C8": {
    "review": "STORE premise, proved from the ROM. Via 0812F0CC at 0x080C13D0, 0812E4F4 stores at 0x0812E540 each equipped weapon (slots record+0x2A..+0x32; field 6 in {1,2}, type != 0x14) into the caller's u16[2]; no record holds more than two. Validator 080CABA8 accepts at most two (1,409,110 emulated calls). Slot writes: item 0 (job change 080C8C24 empties), validated menu commits (0x0807AF06), gated Draw Weapon (080269D8/080287C4, AI 080C13C8), templates (2,850 + 5, each <= 2), swaps or copies of earlier loadouts; a model of these writes never reaches three, and does without the gates. Premises: P1 saved or linked records hold game-written loadouts (load checks magic and checksum only: 0813B57C); P2 scene indices 1..442; P3 no writer beyond the scans (other computed-pointer or block stores not excluded).",
    "rows": [
      {
        "bound": 2,
        "callee": "0x0812E4F4",
        "site": "0x0812E540"
      }
    ]
  }
}
```

Two ways a retry could go. One is evidence that the count is signed, such as a merged declaration or a caller that
types it so. The other is an unsigned spelling with a meaning that keeps the object pointer in `r4`.
