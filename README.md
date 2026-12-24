# ![Final Fantasy Tactics Advance decompilation](docs/clan-crest.svg)

A matching C decompilation of **Final Fantasy Tactics Advance** for the Game Boy Advance. Each recovered function is compiled and compared byte for byte with the USA and Australia cartridge.

[Build the project](#build-the-project) · [Match a function](#match-a-function) · [Source map](docs/modules.md) · [Cartridge notes](docs/cartridge.md)

<!-- ffta-status:start -->

## Decompilation progress

| Metric | Matched / indexed | Progress |
| :--- | ---: | :---: |
| Functions matched | 5,505 / 5,775 | **95.32%**<br><img src="/docs/badges/functions.svg" width="82" alt=""> |
| Bytes matched | 1,137,070 / 1,345,092 | **84.53%**<br><img src="/docs/badges/bytes.svg" width="82" alt=""> |

Each match reproduces the original ROM bytes. Byte coverage counts overlapping function spans once.

<details>
<summary>ROM regions and library units</summary>

The main index covers functions starting below `0x08150000`. Its totals can change as function boundaries are recovered.

**Additional verified late-ROM spans: 21 functions; 3,236 complete-body bytes.** These are counted separately.

[Functions badge](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fshubshub%2Ffftadecomp%2Fbadges%2Ffunctions.json) · [Bytes badge](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fshubshub%2Ffftadecomp%2Fbadges%2Fbytes.json)

Matched bytes by 64 KiB ROM region

```
0x08000000  █████████████████░░░   84.9%    487/506 fns
0x08010000  █████████████████░░░   87.4%    438/454 fns
0x08020000  ███████████████████░   92.8%    397/410 fns
0x08030000  ███████████████████░   94.4%    173/177 fns
0x08040000  █████████████░░░░░░░   67.3%    194/207 fns
0x08050000  ██████████████████░░   87.9%    190/196 fns
0x08060000  ██████████████████░░   92.4%    276/283 fns
0x08070000  █████████████████░░░   83.3%      73/80 fns
0x08080000  ██████████████░░░░░░   67.6%    166/178 fns
0x08090000  ██████████████████░░   91.3%    288/296 fns
0x080A0000  █████████████░░░░░░░   64.7%    134/146 fns
0x080B0000  ████████████░░░░░░░░   57.8%    150/161 fns
0x080C0000  ██████████████████░░   92.2%    479/488 fns
0x080D0000  ██████████████████░░   89.2%    454/465 fns
0x080E0000  █████████████████░░░   86.6%    146/155 fns
0x080F0000  █████████████████░░░   83.3%    115/129 fns
0x08100000  ██████████████████░░   90.0%    110/115 fns
0x08110000  ██████████████████░░   92.4%    134/140 fns
0x08120000  ███████████████████░   93.8%    409/416 fns
0x08130000  ██████████████████░░   88.3%    429/439 fns
0x08140000  ██████████████████░░   90.2%    263/334 fns
0x08150000+ assets and data; 1,340 index entries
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
| Everything outside library units | | default | 5,370 / 5,639 | |

</details>

<!-- ffta-status:end -->

72 of the 5,775 functions are hand-written assembly and are counted like all others.

## Build the project

Clone the game and its toolkit side by side. You'll need Python 3, Make, Capstone, and your own copy of the game.

```sh
git clone https://github.com/shubshub/fftadecomp.git
git clone https://github.com/shubshub/fftadecomp-kit.git
cd fftadecomp
python3 -m pip install capstone
```

Place your ROM in the project root as `baserom.bin`, then run `make split check`. This splits the ROM using the tracked index, rebuilds it, and checks that every byte agrees.

| Cartridge | Size | SHA-1 |
| :--- | ---: | :--- |
| USA / Australia · `AFXE` | 16 MiB | `4ac05441f4de70a4ec3dd932116346c61b8783d9` |

## Match a function

1. Set up [agbcc and the ARM toolchain](docs/toolchain.md). Try `make match ADDR=0x08017514` to reproduce an existing match.
2. Pick an open address from the [function index](symbols/functions.txt). Check and claim it with the [reservation tool](https://github.com/shubshub/fftadecomp-kit/blob/main/AGENTS.md) before writing C.
3. Run the match command with the address you claimed. A byte-identical function goes in [src](src/) with its [match report](docs/match/). Keep partial recoveries and notes in [Parked](Parked/), then release the address.

The [contributor guide](AGENTS.md) covers source placement and the publication checks. The [module map](docs/modules.md) groups recovered code by the game state it uses.
