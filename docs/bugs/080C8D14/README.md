# func_080C8D14: reads an ability through a meaningless pointer, without consequence

**Status: reachable, as far as the code shows, and harmless. Not observed in play.**
The function lists the abilities that an item teaches. For the items 343, 345 and 346
its table names job 255, which stands for "no job". The ROM looks this job up all the
same, gets a meaningless pointer and reads the ability's number through it. No caller
uses the number.

## The bug

```
080C8D72  adds  r3, r0, #0             ; func_080CD480(category of job 255, n)
080C8D74  strh  r4, [r7]               ; count = 1
080C8D76  ldrh  r0, [r3]               ; the ability's number  <- BUG: r3 is no pointer
080C8D78  strh  r0, [r7, #4]
```

The table at 0x08520080 has one row per kind of item: a count, then pairs of a job and
the place of an ability in the list of the job's race. In the rows 214 to 221 the job is
255. The job table at 0x08521A14 has no row 255, so the race is read from other data
(it is 128). `func_080CD480` then takes entry 128 of the table of 24 list pointers at
0x0851BA84. That word is data of an ability, not a pointer.

## Trigger

Calling the function for one of these items:

| item | row | address read |
|---|---|---|
| 343 | 218 | 0x01050177 |
| 345 | 220 | 0x0105016F |
| 346 | 221 | 0x0105017F |

No other item from 0 to 375 does this. `func_0806FB50`, the shop's panel, calls the
function for every item, these three included.

**Shown.** The ROM's function reads these three addresses, and the number it stores is
whatever comes back.

**Not shown.** A visit to the shop with one of these items.

## Behaviour

A GBA has no memory at these addresses. A read returns what was last on the bus, and
nothing stops. The function stores it as the ability's number, next to job 255. The
count, the job and the return value are right.

With the fix, the number is 0 and nothing else changes. For all other items the ROM and
the BUGFIX build return the same list.

## Impact

None: no caller uses the number. The three items are of kind 0x1B, and in the C sources
each of the six callers sorts them out:

| caller | how |
|---|---|
| `func_0806F994`, `func_0806FABC`, `func_0808C630` | test the kind first and don't call |
| `func_0806FB50` | sets the count to 0 after the call |
| `func_080670B4`, `func_08068998` | test the job for 255 before they use an entry |

For `func_0806F994` and `func_0808C630` that was also run on the ROM. The other four were
only read.

## Developer intent

255 was put into the table on purpose: two callers test for it. The function itself was
most likely written for real jobs and not changed when these items were added.

## The fix

```c
#ifdef BUGFIX
        if (table->entries[0][0] == 0xFF) {
            out->count = 1;
            out->entries[0].kind = 1;
            out->entries[0].sources[0] = 0xFF;
            return 1;
        }
#endif
```

The list was cleared before, so the ability's number stays 0.

## Reproduction

```
python3 docs/bugs/080C8D14/repro.py [path/to/baserom.bin]
```

It checks that the default build links to the ROM bytes, then runs the ROM's function and
the BUGFIX build for the items 0 to 375. The three items run with two different values
behind the wrong address, which shows that the stored number comes from there. It needs
unicorn and the toolchain; see the header of `repro.py`.
