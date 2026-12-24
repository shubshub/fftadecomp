# match report - 0x080FEBDC

* source: `src/080FEBDC.c`
* verification: `elf-symbol-thumb-data-buffer-calls-v1`
* frame premise: `untracked-pointer-frame-v1`; unproved premise: no pointer the walk does not derive from SP (an incoming argument, a word read from memory, a result of code the walk does not inspect, or an absolute address) addresses stack that this function or a callee the walk inspects has allocated, except an escaped address used only as an escape premise of this report states; and no code the walk does not inspect (a callee, the BIOS, DMA or an interrupt handler) writes that stack other than the stack arguments it is passed, except as a summary or premise line of this report states
* source SHA-256: `031bf1311d38c0b267f285ee57da7b8e68bb847351bdab5c71bc12fc1527d044`
* stack frame: fixed Thumb frames and bounded stack aliases with return provenance
* buffer calls: ROM-checked bounded register and stack buffer arguments with returned alias provenance
* buffer proof SHA-256: `3afc78e2fd4597ea622aa9a5afced68d4a3beb1ba97f9ab601c8d68c3e9aebca`
* buffer copy summary: `pinned-copy-helper-summary-v1` 0x081443FC at 0x080FED04: count 3, destination sp+28, source external; returns r0=sp+28; drops none; pointer words 0; contract 16 cases 13483e60f6bfb622
* buffer motion wrapper: `pinned-motion-wrapper-summary-v1`: a direct call to a pinned motion-task wrapper, summarised from its pinned bytes and those of the scheduler and the callback (executed on every run); the caller's local addresses are only read through, inside the recorded offsets, and the words that still hold them below SP are tracked
* buffer motion wrapper facts: 0x080D62CC callback 0x080D5A60 (message copy at entry-SP-164, phase 0, one call on each of 8 paths); bodies 0x03005EE8:7355c066ceefe4e2 0x08005954:4e3fba4f8cb6ee77 0x08005B6C:c6a20896e48a2d20 0x080D5A60:c2c1c857ef5e3767 0x080D62CC:9c62178bdd1d83d1 0x0814224C:dd9261f0471768ed 0x08142250:477db9ac7ca5efc1; R1 read at +0:2 +2:2; R2 read at +0:2 +2:2; W5 read at +16:4; written through W5; kept outside the frames R0 R3 W0 W1 W2 W3 W5; used as numbers W5; argument words 6; opaque 0x08005976:allocator 0x08005984:zero fill 0x03005E79 (callee-saved there: S10 S11 W4 W5; frame addresses passed: 0x08005976:r3=entry-SP-56 0x08005976:r9=entry-SP-56 0x08005984:r9=entry-SP-56); untracked accesses at 0x08005972 0x0800598C 0x0800599C 0x080059A6 0x080059A8 0x080059B0 0x080059C6 0x080059CC 0x080059D6 0x080059E0 0x080059E2 0x080059EA 0x08005B80 0x08005B8E 0x08005B90; results r0=allocation+0 r1=LR r2=0x1 r3=S8 r12=unknown; words below SP entry-SP-188=S10 entry-SP-180=mixed(W4) entry-SP-176=W5 entry-SP-144=mixed(W4) entry-SP-132=W4 entry-SP-116=W2 entry-SP-108=W5 entry-SP-104=W1 entry-SP-100=W3 entry-SP-92=W0 entry-SP-84=R0 entry-SP-72=mixed(R3,W0) entry-SP-68=mixed(W1) entry-SP-64=W2 entry-SP-60=W3 entry-SP-36=mixed(W4) entry-SP-28=S8 entry-SP-24=S9 entry-SP-20=S4 entry-SP-16=S5 entry-SP-12=S6 entry-SP-8=S7 entry-SP-4=LR; message copied by the boot image routine 0x03005EE8 called at 0x080D5ABA; allocation bytes copied from bytes nothing wrote: +50 +51; caller released words at entry-SP-28 entry-SP-24
* buffer motion wrapper site: 0x080D62CC at 0x080FEC82: local addresses R1=sp+36 R2=sp+40 S4=sp+40 S5=sp+36; returns released entry-SP-20=sp+40 released entry-SP-16=sp+36; pointer words passed 0; facts bdb2c5a7412feb26
* buffer motion wrapper premise: the allocator func_08007138 and the zero fill called through _call_via_r2 at 0x08005984 (neither is walked; the fill is IWRAM code) each preserve SP and R4-R11, keep none of their argument values (the frame addresses listed as passed included) once they return, read and write no stack word at or above their entry SP, and read no stack word below it that they did not write first; the allocator returns an allocation separate from every stack word; the zero fill writes only that allocation; the untracked loads and stores (through scheduler list nodes, the manager, the parent and fixed RAM addresses) touch no stack word and not the allocation's callback word; the pinned bodies terminate
* buffer stack index: `default-stack-index-retry-v1` after `unsupported stack-alias use or escape`: variable private-stack-array indices retried after the plain walk refused: every access proved by in-function value ranges to touch only allocated local words, initialised ones for a load, or, for a load only, bounded by a reviewed premise row that the proof does not check; no ranged address stored, pushed, compared, passed or returned, and one held in R4-R11 at a call only where the callee-saved watch admits that call; 1 accesses proved by in-function ranges, 0 loads under reviewed premise rows, 1 variable derivations
* buffer stack index access: site 0x080FED16 load width 1 entry_SP-0x2c..-0x2a step 2^0, proved
* buffer stack index initialisation: copy helper 0x081443FC at 0x080FED04 writes entry_SP-0x2c..-0x29 from a non-local source
* buffer released word join: `conflicted-word-join-v1` walk 0x080FEBDC join 0x080FEE4E keeps released word entry_SP-0x5c (holding entry_SP-0x26 or entry_SP-0x20) with no known value: never read, as no released word is, and never passed to a call the walk inspects
* buffer forwarded slots: `default-forwarded-buffer-slots-v1` inspected callees store owner frame pointers in their own frames, tracked word by word: 0x080DBDA0 store 0x080DBDB2 word entry_SP-0x1c = owner entry_SP-0x22, 0x080DBDA0 store 0x080DBDB2 word entry_SP-0x1c = owner entry_SP-0x1e, 0x080DBDA0 store 0x080DBDB4 word entry_SP-0x18 = owner entry_SP-0x30, 0x080DBDA0 store 0x080DBDB4 word entry_SP-0x18 = owner entry_SP-0x2e, 0x080DBDC8 store 0x080DBDDA word entry_SP-0x14 = owner entry_SP-0x26; released inside callees at 0x080DBDC0 in 0x080DBDA0, 0x080DBDE4 in 0x080DBDC8; released below the owner's SP after call 0x080FEC44: entry_SP-0x64 entry_SP-0x60, call 0x080FEC5A: entry_SP-0x64 entry_SP-0x60, call 0x080FEC82: entry_SP-0x5c entry_SP-0x58, call 0x080FED90: entry_SP-0x5c; trusted calls while released words exist: 0x080FEDB4 to 0x080D6098, 0x080FEDDE to 0x080DCFE4
* buffer forwarded slot premise: unproved runtime premise: a trusted call (a callee called without stack pointer arguments while every released word is below the caller's SP, or a summarised BIOS call; it is not inspected), including everything it calls, does not read a stack word below the trusted callee's entry SP before writing it, and neither do interrupt handlers or the code that runs after the owner returns, so no released forwarded pointer word is read
* buffer IWRAM image: `iwram-boot-image-unmodified-v1` 0x03005E78-0x03005F28 = ROM 0x08A38A2C (176 bytes, SHA-256 ce26dd719323641c1c4cbfa501368306ce6e31e193dabce7e84c7067f7590130) copied by CpuSet at 0x08002796 in 0x08002768, reached on every path 0x080000C0 -> 0x08000254 -> 0x08002710 -> 0x08002768; calls 0x080D5ABA -> 0x03005EE8; ROM words inside 0x080027B4=0x03005E78, 0x08166F00=0x03F1DEDC, 0x081B4E3C=0x03F1DECC, 0x081B4F60=0x03F1DECD, 0x081CD458=0x0300DF1D, 0x0821C0E0=0x031ADECE, 0x08227098=0x0318DEE4, 0x08227A60=0x034ADE9C, 0x082315C0=0x03F2DEDB, 0x0824574C=0x03DFDEB0, 0x08254B68=0x030EDEE9, 0x08265E38=0x03EBDED3, 0x082746A0=0x038BDF09, 0x0827D80C=0x03EC5F22, 0x0827F780=0x03F3DECB, 0x082A6AB4=0x03F1DEC1, 0x082B4474=0x03F4DEE7, 0x082C0D18=0x0303DED3, 0x08314510=0x03F2DED6, 0x0831C094=0x0317DED6, 0x08320994=0x03EADEEC, 0x0836D4B8=0x03005E79, 0x0836D4BC=0x03005EE9, 0x0836D4C0=0x03005EAD, 0x083B24C0=0x0380DEEE, 0x083C3AD8=0x0380DEEF, 0x083C3B3C=0x0398DE80, 0x0856EA04=0x0380DEDD, 0x08574C90=0x0380DF11, 0x085A9C4C=0x03885F12, 0x085B57C8=0x0380DECA, 0x085FC4C4=0x0388DF00, 0x0860F948=0x0311DED4, 0x0860FCCC=0x0311DED4, 0x0860FDEC=0x0311DEED, 0x08610044=0x0311DED4, 0x08611FBC=0x0388DEEE, 0x0861B64C=0x03885F17, 0x08631118=0x03685ED4, 0x08634C54=0x03B0DEFF, 0x08634CEC=0x0390DEEF, 0x0863F390=0x0388DF17, 0x08657F18=0x0380DEFE, 0x08687524=0x0380DEF1, 0x0868F888=0x03905EC5, 0x086B2870=0x0322DEDE, 0x08700760=0x0324DEFE, 0x0872AC80=0x0354DEEE, 0x087495CC=0x0376DEFF, 0x087888C0=0x03DEDEEE, 0x088FD9EC=0x03005F06, 0x088FFFB8=0x03F0DF10, 0x089001F0=0x03D0DF27, 0x0890A02C=0x03505F1C, 0x0890A034=0x03A05F04, 0x08911A50=0x0310DEED, 0x08925288=0x0300DF13, 0x089252EC=0x0300DEEE, 0x08933160=0x0300DEC3, 0x0893C29C=0x03B1DF20, 0x089532B8=0x0342DE92, 0x08953CD0=0x03645F22, 0x089771C0=0x0386DE82; premise: the image is unmodified from the boot copy to each call: no computed store, DMA, image routine or later copy writes it (not proved; the listed ROM words are every aligned word whose value lies inside it)
* callee-saved premise: call at 0x080058E0 in 0x080058A4 through _call_via_r3 to an unknown address, with the frame word at sp+52 depending on owner stack addresses; unproved premise: code reached through an unresolved function pointer, or outside ROM, uses the values those registers hold on entry only to save and restore them, neither reads nor writes those frame words, and returns no address into the caller's frame except within the objects it is given
* callee-saved premise: call at 0x08005984 in 0x08005954 through _call_via_r2 resolved to 0x03005E79 (IWRAM), with R9 and the frame words at sp+132,sp+144,sp+148,sp+168 depending on owner stack addresses and R12 holding a frame address a callee returned; unproved premise: code reached through an unresolved function pointer, or outside ROM, uses the values those registers hold on entry only to save and restore them, neither reads nor writes those frame words, returns no address into the caller's frame except within the objects it is given, and does not branch to the address R12 holds
* callee-saved premise: call at 0x08005A08 in 0x08005954 through _call_via_r3 to an unknown address, with R4,R5,R9 and the frame words at sp+132,sp+144,sp+148,sp+168 depending on owner stack addresses and R12 holding a frame address a callee returned; unproved premise: code reached through an unresolved function pointer, or outside ROM, uses the values those registers hold on entry only to save and restore them, neither reads nor writes those frame words, returns no address into the caller's frame except within the objects it is given, and does not branch to the address R12 holds
* callee-saved premise: call at 0x08006F22 in 0x08006EC0 through _call_via_r2 resolved to 0x03005E79 (IWRAM), with R9 and the frame words at sp+168,sp+180,sp+184,sp+204 depending on owner stack addresses and R12 holding a frame address a callee returned; unproved premise: code reached through an unresolved function pointer, or outside ROM, uses the values those registers hold on entry only to save and restore them, neither reads nor writes those frame words, returns no address into the caller's frame except within the objects it is given, and does not branch to the address R12 holds
* callee-saved premise: call at 0x080109C8 in 0x0801093C through _call_via_r3 resolved to 0x03005EE9 (IWRAM), with the frame word at sp+160 depending on owner stack addresses; unproved premise: code reached through an unresolved function pointer, or outside ROM, uses the values those registers hold on entry only to save and restore them, neither reads nor writes those frame words, and returns no address into the caller's frame except within the objects it is given
* callee-saved premise: code not walked from 0x080058E0 in 0x080058A4 can reach the uninitialised, partly overwritten or unknown-provenance frame words at sp+0,sp+4,sp+8,sp+12,sp+16,sp+20,sp+24; unproved premise: those words hold no frame address that earlier code left there, and code that is not walked neither copies nor builds an address from part of a frame address or from an address of unknown provenance
* callee-saved premise: code not walked from 0x08005984 in 0x08005954 can reach the uninitialised, partly overwritten or unknown-provenance frame words at sp+0,sp+4,sp+8,sp+12,sp+16,sp+20,sp+24,sp+80,sp+84,sp+88,sp+100; unproved premise: those words hold no frame address that earlier code left there, and code that is not walked neither copies nor builds an address from part of a frame address or from an address of unknown provenance
* callee-saved premise: code not walked from 0x08005A08 in 0x08005954 can reach the uninitialised, partly overwritten or unknown-provenance frame words at sp+0,sp+80,sp+84,sp+88,sp+92,sp+96,sp+100,sp+104,sp+108,sp+112,sp+116,sp+120,sp+124,sp+128,sp+132,sp+136,sp+140,sp+144,sp+148,sp+152,sp+156; unproved premise: those words hold no frame address that earlier code left there, and code that is not walked neither copies nor builds an address from part of a frame address or from an address of unknown provenance
* callee-saved premise: code not walked from 0x08006F22 in 0x08006EC0 can reach the uninitialised, partly overwritten or unknown-provenance frame words at sp+36,sp+40,sp+44,sp+48,sp+52,sp+56,sp+60,sp+116,sp+120,sp+124,sp+136; unproved premise: those words hold no frame address that earlier code left there, and code that is not walked neither copies nor builds an address from part of a frame address or from an address of unknown provenance
* mapping SHA-256: `898ebf60772b45732d89cc648958097fd14e40406ec37651b7e9e19cc9a1fb99`
* control flow: direct Thumb BL with ordinary ARM ABI call summaries
* data symbols SHA-256: `ce60f77108f5abc87c5911d2474e700510ee86c542545c572652f4b6768c1183`
* data buffer calls: typed ABS32 object literals beside the ROM-checked version-2 buffer proof; every reached RAM/ROM address word typed; premise, not checked: named objects do not overlap any live stack
* data buffer manifest: `{"calls":[[104,"func_080DBDA0"],[126,"func_080DBDA0"],[166,"func_080D62CC"],[224,"func_080D5DD4"],[238,"func_0801121C"],[246,"func_080D4704"],[264,"func_080D5C20"],[296,"func_081443FC"],[356,"func_080D5DD4"],[392,"func_080D6530"],[414,"func_08011428"],[436,"func_080DBDC8"],[472,"func_080D6098"],[514,"func_080DCFE4"],[560,"func_080D4774"],[578,"func_080D5F24"],[596,"func_080D6134"],[614,"func_080DBA5C"]],"data":[[276,"data_084FBA40",0],[284,"data_08949ADC",0],[532,"data_08149DCC",0],[540,"data_084FBA40",0],[544,"data_0839E0FC",0],[548,"data_0839E194",0]],"functions":[]}`
* data buffer proof SHA-256: `cf42d2d09a00226cd38ad2db537be0e2a66e9f9f7f385b31ce6151642932c601`
* compiler: `$HOME/agbcc/gcc/agbcc -mthumb-interwork -O2`
* verified extent: complete ELF function symbol, including literal pools
* relocations: none
* ROM bytes: `f0b54f464646c0b48bb081460f1c161c39888022520091421ed0914202dc00290bd027e181204000814279d0814242db0130814200d1f7e01ce1311cf831786808600431b8680860b118f8680860b88ab0703e2030800de1301cf830006809ad6a462632291c06abddf7acf8301cfc3000680aac6a462a326b461a33211cddf7a1f88221490070181c235b4200933c210191311d029178310391002104914a460592291c221cd7f723fb311cf431086038880130dde030880138308000040414002c00d0d6e013480423f25e311c7c3100254b5f104900910621019102940221d7f78af882225200b1180860012112f7a7fa0a484946d5f717fd92235b00f1180860301cf4300068d6f79cff348038880130aee040ba4f08a1030000dc9a940807ac3c49201c032245f07afb0025f420801980460022b15e60190078814219d14900301d40180023c25e301c7c3040180021435e3048009006200190002002902e480321d7f748f8aa0084235b00f11889180860681c0006050e022ddad930880130308045462868d7f7e4fb051c40460560002d6ed1822149007418206812f755fb2560301cfc30006808ac6d462235211c2a1cddf71af80022a05e0023e95e032200928a256d0072190192144a02924a46039200220123d7f770f990235b00f1180860b078012811d1143d701900680c49042200924a4601921e2202920c221e23def701f994235b00f1180860388801302ee0cc9d1408a103000040ba4f08fce0390894e1390892256d0074192068d5f7b2fc206000281cd18421490070180321d7f781f80006002813d090225200b4182068d7f780f9206000280ad194235b00f4182068dcf70bfe2060002801d10220388000200bb018bc9846a146f0bc02bc0847` (644 bytes)
* compiled : `f0b54f464646c0b48bb081460f1c161c39888022520091421ed0914202dc00290bd027e181204000814279d0814242db0130814200d1f7e01ce1311cf831786808600431b8680860b118f8680860b88ab0703e2030800de1301cf830006809ad6a462632291c06abddf7acf8301cfc3000680aac6a462a326b461a33211cddf7a1f88221490070181c235b4200933c210191311d029178310391002104914a460592291c221cd7f723fb311cf431086038880130dde030880138308000040414002c00d0d6e013480423f25e311c7c3100254b5f104900910621019102940221d7f78af882225200b1180860012112f7a7fa0a484946d5f717fd92235b00f1180860301cf4300068d6f79cff348038880130aee040ba4f08a1030000dc9a940807ac3c49201c032245f07afb0025f420801980460022b15e60190078814219d14900301d40180023c25e301c7c3040180021435e3048009006200190002002902e480321d7f748f8aa0084235b00f11889180860681c0006050e022ddad930880130308045462868d7f7e4fb051c40460560002d6ed1822149007418206812f755fb2560301cfc30006808ac6d462235211c2a1cddf71af80022a05e0023e95e032200928a256d0072190192144a02924a46039200220123d7f770f990235b00f1180860b078012811d1143d701900680c49042200924a4601921e2202920c221e23def701f994235b00f1180860388801302ee0cc9d1408a103000040ba4f08fce0390894e1390892256d0074192068d5f7b2fc206000281cd18421490070180321d7f781f80006002813d090225200b4182068d7f780f9206000280ad194235b00f4182068dcf70bfe2060002801d10220388000200bb018bc9846a146f0bc02bc0847`
* source plausibility: plausible
* hand-asm allow list: not listed

**MATCH - byte identical** - 644/644 bytes

```
compiled                                rom
push {r4, r5, r6, r7, lr}               push {r4, r5, r6, r7, lr}
mov r7, sb                              mov r7, sb
mov r6, r8                              mov r6, r8
push {r6, r7}                           push {r6, r7}
sub sp, #0x2c                           sub sp, #0x2c
mov sb, r0                              mov sb, r0
adds r7, r1, #0                         adds r7, r1, #0
adds r6, r2, #0                         adds r6, r2, #0
ldrh r1, [r7]                           ldrh r1, [r7]
movs r2, #0x80                          movs r2, #0x80
lsls r2, r2, #1                         lsls r2, r2, #1
cmp r1, r2                              cmp r1, r2
beq #0x80fec34                          beq #0x80fec34
cmp r1, r2                              cmp r1, r2
bgt #0x80fec00                          bgt #0x80fec00
cmp r1, #0                              cmp r1, #0
beq #0x80fec16                          beq #0x80fec16
b #0x80fee50                            b #0x80fee50
movs r0, #0x81                          movs r0, #0x81
lsls r0, r0, #1                         lsls r0, r0, #1
cmp r1, r0                              cmp r1, r0
beq #0x80fecfc                          beq #0x80fecfc
cmp r1, r0                              cmp r1, r0
blt #0x80fec92                          blt #0x80fec92
adds r0, #1                             adds r0, #1
cmp r1, r0                              cmp r1, r0
bne #0x80fec14                          bne #0x80fec14
b #0x80fee04                            b #0x80fee04
b #0x80fee50                            b #0x80fee50
adds r1, r6, #0                         adds r1, r6, #0
adds r1, #0xf8                          adds r1, #0xf8
ldr r0, [r7, #4]                        ldr r0, [r7, #4]
str r0, [r1]                            str r0, [r1]
adds r1, #4                             adds r1, #4
ldr r0, [r7, #8]                        ldr r0, [r7, #8]
str r0, [r1]                            str r0, [r1]
adds r1, r6, r2                         adds r1, r6, r2
ldr r0, [r7, #0xc]                      ldr r0, [r7, #0xc]
str r0, [r1]                            str r0, [r1]
ldrh r0, [r7, #0x14]                    ldrh r0, [r7, #0x14]
strb r0, [r6, #2]                       strb r0, [r6, #2]
movs r0, #0x3e                          movs r0, #0x3e
strh r0, [r6]                           strh r0, [r6]
b #0x80fee50                            b #0x80fee50
adds r0, r6, #0                         adds r0, r6, #0
adds r0, #0xf8                          adds r0, #0xf8
ldr r0, [r0]                            ldr r0, [r0]
add r5, sp, #0x24                       add r5, sp, #0x24
mov r2, sp                              mov r2, sp
adds r2, #0x26                          adds r2, #0x26
adds r1, r5, #0                         adds r1, r5, #0
add r3, sp, #0x18                       add r3, sp, #0x18
bl #0x80dbda0                           bl #0x80dbda0
adds r0, r6, #0                         adds r0, r6, #0
adds r0, #0xfc                          adds r0, #0xfc
ldr r0, [r0]                            ldr r0, [r0]
add r4, sp, #0x28                       add r4, sp, #0x28
mov r2, sp                              mov r2, sp
adds r2, #0x2a                          adds r2, #0x2a
mov r3, sp                              mov r3, sp
adds r3, #0x1a                          adds r3, #0x1a
adds r1, r4, #0                         adds r1, r4, #0
bl #0x80dbda0                           bl #0x80dbda0
movs r1, #0x82                          movs r1, #0x82
lsls r1, r1, #1                         lsls r1, r1, #1
adds r0, r6, r1                         adds r0, r6, r1
movs r3, #0x1c                          movs r3, #0x1c
rsbs r3, r3, #0                         rsbs r3, r3, #0
str r3, [sp]                            str r3, [sp]
movs r1, #0x3c                          movs r1, #0x3c
str r1, [sp, #4]                        str r1, [sp, #4]
adds r1, r6, #4                         adds r1, r6, #4
str r1, [sp, #8]                        str r1, [sp, #8]
adds r1, #0x78                          adds r1, #0x78
str r1, [sp, #0xc]                      str r1, [sp, #0xc]
movs r1, #0                             movs r1, #0
str r1, [sp, #0x10]                     str r1, [sp, #0x10]
mov r2, sb                              mov r2, sb
str r2, [sp, #0x14]                     str r2, [sp, #0x14]
adds r1, r5, #0                         adds r1, r5, #0
adds r2, r4, #0                         adds r2, r4, #0
bl #0x80d62cc                           bl #0x80d62cc
adds r1, r6, #0                         adds r1, r6, #0
adds r1, #0xf4                          adds r1, #0xf4
str r0, [r1]                            str r0, [r1]
ldrh r0, [r7]                           ldrh r0, [r7]
adds r0, #1                             adds r0, #1
b #0x80fee4e                            b #0x80fee4e
ldrh r0, [r6]                           ldrh r0, [r6]
subs r0, #1                             subs r0, #1
strh r0, [r6]                           strh r0, [r6]
lsls r0, r0, #0x10                      lsls r0, r0, #0x10
asrs r4, r0, #0x10                      asrs r4, r0, #0x10
cmp r4, #0                              cmp r4, #0
beq #0x80feca2                          beq #0x80feca2
b #0x80fee50                            b #0x80fee50
ldr r0, [pc, #0x4c]                     ldr r0, [pc, #0x4c]
movs r3, #4                             movs r3, #4
ldrsh r2, [r6, r3]                      ldrsh r2, [r6, r3]
adds r1, r6, #0                         adds r1, r6, #0
adds r1, #0x7c                          adds r1, #0x7c
movs r5, #0                             movs r5, #0
ldrsh r3, [r1, r5]                      ldrsh r3, [r1, r5]
ldr r1, [pc, #0x40]                     ldr r1, [pc, #0x40]
str r1, [sp]                            str r1, [sp]
movs r1, #6                             movs r1, #6
str r1, [sp, #4]                        str r1, [sp, #4]
str r4, [sp, #8]                        str r4, [sp, #8]
movs r1, #2                             movs r1, #2
bl #0x80d5dd4                           bl #0x80d5dd4
movs r2, #0x82                          movs r2, #0x82
lsls r2, r2, #1                         lsls r2, r2, #1
adds r1, r6, r2                         adds r1, r6, r2
str r0, [r1]                            str r0, [r1]
movs r1, #1                             movs r1, #1
bl #0x801121c                           bl #0x801121c
ldr r0, [pc, #0x28]                     ldr r0, [pc, #0x28]
mov r1, sb                              mov r1, sb
bl #0x80d4704                           bl #0x80d4704
movs r3, #0x92                          movs r3, #0x92
lsls r3, r3, #1                         lsls r3, r3, #1
adds r1, r6, r3                         adds r1, r6, r3
str r0, [r1]                            str r0, [r1]
adds r0, r6, #0                         adds r0, r6, #0
adds r0, #0xf4                          adds r0, #0xf4
ldr r0, [r0]                            ldr r0, [r0]
bl #0x80d5c20                           bl #0x80d5c20
strh r4, [r6]                           strh r4, [r6]
ldrh r0, [r7]                           ldrh r0, [r7]
adds r0, #1                             adds r0, #1
b #0x80fee4e                            b #0x80fee4e
add r4, sp, #0x1c                       add r4, sp, #0x1c
ldr r1, [pc, #0xf0]                     ldr r1, [pc, #0xf0]
adds r0, r4, #0                         adds r0, r4, #0
movs r2, #3                             movs r2, #3
bl #0x81443fc                           bl #0x81443fc
movs r5, #0                             movs r5, #0
movs r0, #0xf4                          movs r0, #0xf4
adds r0, r0, r6                         adds r0, r0, r6
mov r8, r0                              mov r8, r0
movs r2, #0                             movs r2, #0
ldrsh r1, [r6, r2]                      ldrsh r1, [r6, r2]
adds r0, r4, r5                         adds r0, r4, r5
ldrb r0, [r0]                           ldrb r0, [r0]
cmp r1, r0                              cmp r1, r0
bne #0x80fed50                          bne #0x80fed50
lsls r1, r1, #1                         lsls r1, r1, #1
adds r0, r6, #4                         adds r0, r6, #4
adds r0, r0, r1                         adds r0, r0, r1
movs r3, #0                             movs r3, #0
ldrsh r2, [r0, r3]                      ldrsh r2, [r0, r3]
adds r0, r6, #0                         adds r0, r6, #0
adds r0, #0x7c                          adds r0, #0x7c
adds r0, r0, r1                         adds r0, r0, r1
movs r1, #0                             movs r1, #0
ldrsh r3, [r0, r1]                      ldrsh r3, [r0, r1]
ldr r0, [pc, #0xc0]                     ldr r0, [pc, #0xc0]
str r0, [sp]                            str r0, [sp]
movs r0, #6                             movs r0, #6
str r0, [sp, #4]                        str r0, [sp, #4]
movs r0, #0                             movs r0, #0
str r0, [sp, #8]                        str r0, [sp, #8]
ldr r0, [pc, #0xb8]                     ldr r0, [pc, #0xb8]
movs r1, #3                             movs r1, #3
bl #0x80d5dd4                           bl #0x80d5dd4
lsls r2, r5, #2                         lsls r2, r5, #2
movs r3, #0x84                          movs r3, #0x84
lsls r3, r3, #1                         lsls r3, r3, #1
adds r1, r6, r3                         adds r1, r6, r3
adds r1, r1, r2                         adds r1, r1, r2
str r0, [r1]                            str r0, [r1]
adds r0, r5, #1                         adds r0, r5, #1
lsls r0, r0, #0x18                      lsls r0, r0, #0x18
lsrs r5, r0, #0x18                      lsrs r5, r0, #0x18
cmp r5, #2                              cmp r5, #2
bls #0x80fed10                          bls #0x80fed10
ldrh r0, [r6]                           ldrh r0, [r6]
adds r0, #1                             adds r0, #1
strh r0, [r6]                           strh r0, [r6]
mov r5, r8                              mov r5, r8
ldr r0, [r5]                            ldr r0, [r5]
bl #0x80d6530                           bl #0x80d6530
adds r5, r0, #0                         adds r5, r0, #0
mov r0, r8                              mov r0, r8
str r5, [r0]                            str r5, [r0]
cmp r5, #0                              cmp r5, #0
bne #0x80fee50                          bne #0x80fee50
movs r1, #0x82                          movs r1, #0x82
lsls r1, r1, #1                         lsls r1, r1, #1
adds r4, r6, r1                         adds r4, r6, r1
ldr r0, [r4]                            ldr r0, [r4]
bl #0x8011428                           bl #0x8011428
str r5, [r4]                            str r5, [r4]
adds r0, r6, #0                         adds r0, r6, #0
adds r0, #0xfc                          adds r0, #0xfc
ldr r0, [r0]                            ldr r0, [r0]
add r4, sp, #0x20                       add r4, sp, #0x20
mov r5, sp                              mov r5, sp
adds r5, #0x22                          adds r5, #0x22
adds r1, r4, #0                         adds r1, r4, #0
adds r2, r5, #0                         adds r2, r5, #0
bl #0x80dbdc8                           bl #0x80dbdc8
movs r2, #0                             movs r2, #0
ldrsh r0, [r4, r2]                      ldrsh r0, [r4, r2]
movs r3, #0                             movs r3, #0
ldrsh r1, [r5, r3]                      ldrsh r1, [r5, r3]
movs r2, #3                             movs r2, #3
str r2, [sp]                            str r2, [sp]
movs r5, #0x8a                          movs r5, #0x8a
lsls r5, r5, #1                         lsls r5, r5, #1
adds r2, r6, r5                         adds r2, r6, r5
str r2, [sp, #4]                        str r2, [sp, #4]
ldr r2, [pc, #0x50]                     ldr r2, [pc, #0x50]
str r2, [sp, #8]                        str r2, [sp, #8]
mov r2, sb                              mov r2, sb
str r2, [sp, #0xc]                      str r2, [sp, #0xc]
movs r2, #0                             movs r2, #0
movs r3, #1                             movs r3, #1
bl #0x80d6098                           bl #0x80d6098
movs r3, #0x90                          movs r3, #0x90
lsls r3, r3, #1                         lsls r3, r3, #1
adds r1, r6, r3                         adds r1, r6, r3
str r0, [r1]                            str r0, [r1]
ldrb r0, [r6, #2]                       ldrb r0, [r6, #2]
cmp r0, #1                              cmp r0, #1
bne #0x80fedea                          bne #0x80fedea
subs r5, #0x14                          subs r5, #0x14
adds r0, r6, r5                         adds r0, r6, r5
ldr r0, [r0]                            ldr r0, [r0]
ldr r1, [pc, #0x30]                     ldr r1, [pc, #0x30]
movs r2, #4                             movs r2, #4
str r2, [sp]                            str r2, [sp]
mov r2, sb                              mov r2, sb
str r2, [sp, #4]                        str r2, [sp, #4]
movs r2, #0x1e                          movs r2, #0x1e
str r2, [sp, #8]                        str r2, [sp, #8]
movs r2, #0xc                           movs r2, #0xc
movs r3, #0x1e                          movs r3, #0x1e
bl #0x80dcfe4                           bl #0x80dcfe4
movs r3, #0x94                          movs r3, #0x94
lsls r3, r3, #1                         lsls r3, r3, #1
adds r1, r6, r3                         adds r1, r6, r3
str r0, [r1]                            str r0, [r1]
ldrh r0, [r7]                           ldrh r0, [r7]
adds r0, #1                             adds r0, #1
b #0x80fee4e                            b #0x80fee4e
movs r5, #0x92                          movs r5, #0x92
lsls r5, r5, #1                         lsls r5, r5, #1
adds r4, r6, r5                         adds r4, r6, r5
ldr r0, [r4]                            ldr r0, [r4]
bl #0x80d4774                           bl #0x80d4774
str r0, [r4]                            str r0, [r4]
cmp r0, #0                              cmp r0, #0
bne #0x80fee50                          bne #0x80fee50
movs r1, #0x84                          movs r1, #0x84
lsls r1, r1, #1                         lsls r1, r1, #1
adds r0, r6, r1                         adds r0, r6, r1
movs r1, #3                             movs r1, #3
bl #0x80d5f24                           bl #0x80d5f24
lsls r0, r0, #0x18                      lsls r0, r0, #0x18
cmp r0, #0                              cmp r0, #0
beq #0x80fee50                          beq #0x80fee50
movs r2, #0x90                          movs r2, #0x90
lsls r2, r2, #1                         lsls r2, r2, #1
adds r4, r6, r2                         adds r4, r6, r2
ldr r0, [r4]                            ldr r0, [r4]
bl #0x80d6134                           bl #0x80d6134
str r0, [r4]                            str r0, [r4]
cmp r0, #0                              cmp r0, #0
bne #0x80fee50                          bne #0x80fee50
movs r3, #0x94                          movs r3, #0x94
lsls r3, r3, #1                         lsls r3, r3, #1
adds r4, r6, r3                         adds r4, r6, r3
ldr r0, [r4]                            ldr r0, [r4]
bl #0x80dba5c                           bl #0x80dba5c
str r0, [r4]                            str r0, [r4]
cmp r0, #0                              cmp r0, #0
bne #0x80fee50                          bne #0x80fee50
movs r0, #2                             movs r0, #2
strh r0, [r7]                           strh r0, [r7]
movs r0, #0                             movs r0, #0
add sp, #0x2c                           add sp, #0x2c
pop {r3, r4}                            pop {r3, r4}
mov r8, r3                              mov r8, r3
mov sb, r4                              mov sb, r4
pop {r4, r5, r6, r7}                    pop {r4, r5, r6, r7}
pop {r1}                                pop {r1}
bx r1                                   bx r1
```
