# match report - 0x080BDCAC

* source: `src/080BDCAC.c`
* verification: `elf-symbol-cfg-leaf-v2`
* source SHA-256: `5c077c78adc6267752c8c3cdd30ee06404ac5c036c18ff1161d00a004b84ed90`
* compiler: `$HOME/agbcc/gcc/agbcc -mthumb-interwork -O2`
* verified extent: complete ELF function symbol, including literal pools
* relocations: none
* ROM bytes: `0906090e12061b061b0e120d89188022d20080184018012199400278114301707047` (34 bytes)
* compiled : `0906090e12061b061b0e120d89188022d20080184018012199400278114301707047`
* source plausibility: plausible
* hand-asm allow list: not listed

**MATCH - byte identical** - 34/34 bytes

```
compiled                                rom
lsls r1, r1, #0x18                      lsls r1, r1, #0x18
lsrs r1, r1, #0x18                      lsrs r1, r1, #0x18
lsls r2, r2, #0x18                      lsls r2, r2, #0x18
lsls r3, r3, #0x18                      lsls r3, r3, #0x18
lsrs r3, r3, #0x18                      lsrs r3, r3, #0x18
lsrs r2, r2, #0x14                      lsrs r2, r2, #0x14
adds r1, r1, r2                         adds r1, r1, r2
movs r2, #0x80                          movs r2, #0x80
lsls r2, r2, #3                         lsls r2, r2, #3
adds r0, r0, r2                         adds r0, r0, r2
adds r0, r0, r1                         adds r0, r0, r1
movs r1, #1                             movs r1, #1
lsls r1, r3                             lsls r1, r3
ldrb r2, [r0]                           ldrb r2, [r0]
orrs r1, r2                             orrs r1, r2
strb r1, [r0]                           strb r1, [r0]
bx lr                                   bx lr
```
