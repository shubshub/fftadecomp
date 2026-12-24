# match report - 0x080EDBBC

* source: `src/080EDBBC.c`
* verification: `elf-symbol-thumb-calls-v1`
* frame premise: `untracked-pointer-frame-v1`; unproved premise: no pointer the walk does not derive from SP (an incoming argument, a word read from memory, a result of code the walk does not inspect, or an absolute address) addresses stack that this function or a callee the walk inspects has allocated, except an escaped address used only as an escape premise of this report states; and no code the walk does not inspect (a callee, the BIOS, DMA or an interrupt handler) writes that stack other than the stack arguments it is passed, except as a summary or premise line of this report states
* source SHA-256: `6bc69f467752b08b80653e9c386eec8b429caf38dc41932c0c264dc8f8c3facc`
* mapping SHA-256: `b6b262ce762d0526df0d2b965de4b5b1972e53404e36413fd01d43f619029eec`
* control flow: direct Thumb BL with ordinary ARM ABI call summaries
* compiler: `$HOME/agbcc/gcc/agbcc -mthumb-interwork -O2`
* verified extent: complete ELF function symbol, including literal pools
* relocations: none
* ROM bytes: `00b517f7f7ff002801d1002000e0012002bc0847` (20 bytes)
* compiled : `00b517f7f7ff002801d1002000e0012002bc0847`
* source plausibility: plausible
* hand-asm allow list: not listed

**MATCH - byte identical** - 20/20 bytes

```
compiled                                rom
push {lr}                               push {lr}
bl #0x8005bb0                           bl #0x8005bb0
cmp r0, #0                              cmp r0, #0
bne #0x80edbca                          bne #0x80edbca
movs r0, #0                             movs r0, #0
b #0x80edbcc                            b #0x80edbcc
movs r0, #1                             movs r0, #1
pop {r1}                                pop {r1}
bx r1                                   bx r1
```
