<!-- ffta-status:start -->

## Decompilation progress

| Metric | Matched / indexed | Progress |
| :--- | ---: | :---: |
| Functions matched | 5,497 / 5,753 | **95.55%**<br><img src="/docs/badges/functions.svg" width="82" alt=""> |
| Bytes matched | 1,112,230 / 1,345,149 | **82.68%**<br><img src="/docs/badges/bytes.svg" width="82" alt=""> |

Each match reproduces the original ROM bytes. Byte coverage counts overlapping function spans once.

<details>
<summary>ROM regions and library units</summary>

The main index covers functions starting below `0x08150000`. Its totals can change as function boundaries are recovered.

**Additional verified late-ROM spans: 21 functions; 3,236 complete-body bytes.** These are counted separately.

[Functions badge](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fshubshub%2Ffftadecomp%2Fbadges%2Ffunctions.json) · [Bytes badge](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fshubshub%2Ffftadecomp%2Fbadges%2Fbytes.json)

Matched bytes by 64 KiB ROM region

```
0x08000000  █████████████████░░░   85.6%    487/507 fns
0x08010000  █████████████████░░░   87.4%    438/454 fns
0x08020000  ██████████████████░░   92.3%    396/410 fns
0x08030000  ███████████████░░░░░   74.4%    172/177 fns
0x08040000  █████████████░░░░░░░   67.3%    194/207 fns
0x08050000  ██████████████████░░   87.9%    190/196 fns
0x08060000  ████████████████░░░░   81.5%    275/283 fns
0x08070000  █████████████████░░░   83.3%      73/80 fns
0x08080000  ██████████████░░░░░░   67.6%    166/178 fns
0x08090000  ██████████████████░░   90.8%    287/296 fns
0x080A0000  █████████████░░░░░░░   63.9%    133/146 fns
0x080B0000  ████████████░░░░░░░░   57.8%    150/161 fns
0x080C0000  ██████████████████░░   92.2%    479/488 fns
0x080D0000  █████████████████░░░   87.1%    453/465 fns
0x080E0000  █████████████████░░░   86.6%    146/155 fns
0x080F0000  █████████████████░░░   83.3%    115/129 fns
0x08100000  ██████████████████░░   90.0%    110/115 fns
0x08110000  ██████████████████░░   90.8%    133/140 fns
0x08120000  ███████████████████░   93.8%    409/416 fns
0x08130000  ██████████████████░░   88.3%    429/439 fns
0x08140000  █████████████████░░░   85.8%    262/311 fns
0x08150000+ assets and data; 1,339 index entries
```

Library functions below `0x08150000` are included in the totals above; those at or above it are among the additional late-ROM spans.

| Unit | Range | Toolchain | Functions matched | Bytes matched |
|---|---|---|---|---|
| boot -O0 | `0x08000438`-`0x080007C8` | `agbcc-O0-v1` | 10 / 10 | 910 / 910 |
| DMA channel control -O0 | `0x08003A08`-`0x08003A6C` | `agbcc-O0-v1` | 2 / 2 | 98 / 98 |
| agb_flash FLASH512_V130 | `0x0814189C`-`0x0814220C` | `agbcc-O1-v1` | 24 / 24 | 2,406 / 2,406 |
| libgcc dp-bit | `0x08142BE8`-`0x081439C8` | `old-agbcc-O2-v1` | 20 / 20 | 3,538 / 3,538 |
| libgcc fp-bit, _cmpdi2, _lshrdi3 | `0x081439C8`-`0x081443AE` | `old-agbcc-O2-v1` | 22 / 22 | 2,514 / 2,514 |
| m4a.c (MusicPlayer2000) | `0x08145098`-`0x081465E6` | `old-agbcc-O2-v1` | 57 / 58 | 5,424 / 5,428 |
| debug monitor -fprologue-bugfix | `0x08FE1638`-`0x08FE1FF8` | `agbcc-O2-prologue-bugfix-v1` | 4 / 8 | 1,080 / 2,492 |
| Everything outside library units | | default | 5,362 / 5,617 | |

</details>

<!-- ffta-status:end -->
