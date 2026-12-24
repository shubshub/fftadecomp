# match report - 0x080DADBC

* source: `src/080DADBC.c`
* verification: `elf-symbol-thumb-calls-v1`
* frame premise: `untracked-pointer-frame-v1`; unproved premise: no pointer the walk does not derive from SP (an incoming argument, a word read from memory, a result of code the walk does not inspect, or an absolute address) addresses stack that this function or a callee the walk inspects has allocated, except an escaped address used only as an escape premise of this report states; and no code the walk does not inspect (a callee, the BIOS, DMA or an interrupt handler) writes that stack other than the stack arguments it is passed, except as a summary or premise line of this report states
* source SHA-256: `f9e452dc515ff39a19221731b97bffd10690f68e5404b97a633a634b909713de`
* mapping SHA-256: `7e5aa56edc2c33c30c105d9d0542c17fc43dc484d0974ef322b916fd44a12534`
* control flow: direct Thumb BL with ordinary ARM ABI call summaries
* compiler: `$HOME/agbcc/gcc/agbcc -mthumb-interwork -O2`
* verified extent: complete ELF function symbol, including literal pools
* relocations: none
* ROM bytes: `10b5041c2af7f4fe00040549884209d8201c2af7effe002804d1002003e0000000000101012010bc02bc0847` (44 bytes)
* compiled : `10b5041c2af7f4fe00040549884209d8201c2af7effe002804d1002003e0000000000101012010bc02bc0847`
* source plausibility: plausible
* hand-asm allow list: not listed

**MATCH - byte identical** - 44/44 bytes

```
compiled                                rom
push {r4, lr}                           push {r4, lr}
adds r4, r0, #0                         adds r4, r0, #0
bl #0x8005bac                           bl #0x8005bac
lsls r0, r0, #0x10                      lsls r0, r0, #0x10
ldr r1, [pc, #0x14]                     ldr r1, [pc, #0x14]
cmp r0, r1                              cmp r0, r1
bhi #0x80dade0                          bhi #0x80dade0
adds r0, r4, #0                         adds r0, r4, #0
bl #0x8005bb0                           bl #0x8005bb0
cmp r0, #0                              cmp r0, #0
bne #0x80dade0                          bne #0x80dade0
movs r0, #0                             movs r0, #0
b #0x80dade2                            b #0x80dade2
movs r0, #1                             movs r0, #1
pop {r4}                                pop {r4}
pop {r1}                                pop {r1}
bx r1                                   bx r1
```
