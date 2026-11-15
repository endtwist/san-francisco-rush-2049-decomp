# core — STATUS (platform shim, docs/041)

API: `core.h` (stable names; add, don't rename). Validation: `core/test.sh`
(`test_core.c`, 69 checks; ROM/dump checks SKIP when files are missing).

| component | what | validation | state |
|---|---|---|---|
| types | u8..f64, Vec3f, GC_ASSERT_OFFSET/SIZE | compile | done |
| RDRAM mirror | 8 MB big-endian image, KSEG0/KSEG1/phys mapping, typed BE accessors, range-checked (fatal on OOB) | test_core accessors | done |
| dump loader | word-swap de-swap, byte-order autodetect via boot word 0x3C088003 at 0x400 | synthetic dumps in both orders; real dumps: RDRAM 0x80000400..+0x2000 == ROM 0x1000 | done |
| GCFX fixtures | small committed RDRAM slices (save/load) | round trip; used by physics/test.sh | done |
| ROM image | .z64 load (magic check), BE readers | ROM size, internal name, ROM[0x1000] | done |
| os message queues | osCreateMesgQueue/osSendMesg/osJamMesg/osRecvMesg (non-blocking host semantics) | FIFO/jam/full/empty | done |
| events + VI | osSetEventMesg, gc_post_event, osViSetEvent, gc_vi_retrace, osGetCount/osGetTime (781250 ticks/field) | test_core | done |
| PI DMA | osPiStartDma / gc_pi_read / gc_pi_dma_to_rdram from mapped extracted files, ROM image fallback | mapped-file DMA, ROM DMA vs ROM bytes | done |
| cache/addr | osInvalDCache etc. no-ops, osVirtualToPhysical / osPhysicalToVirtual | test_core | done |
| GC_STUB | loud once-per-site stub marker | used by physics | done |
| 0x800992AC verdict | thread entry (id 10, pri 10, queue 0x801427A8) — NOT track_render | static xref + live OSThread record in 2 dumps (test_core) | done |

Not provided (intentionally): threads (osCreateThread/osStartThread),
timers, SI/controller, AI audio DAC, RSP/RDP tasks. Ask core owner / add when
a subsystem needs one — keep it single-threaded and deterministic.
