/* game/libultra/dcache_create_dirty_range.c — HAND decompilation (MusyX engine residue).
 *   function : dcache_create_dirty_range   ROM addr 0x8002C5E0   size 28
 *   why      : no C anywhere; the first loud stub the decompiled audio path hits when it runs
 *              natively (tools/audio/native, docs/063 sec. 8); written from the disassembly:
 *                  or v0,zero,a0 / L: addiu v0,v0,16 / sltu at,v0,a1 / bnez at,L /
 *                  cache 0xD,-16(v0) (delay slot) / jr ra
 *   what     : v0 = a0; do { v0 += 16; cache 0xD (D-cache Create Dirty Exclusive) at v0 - 16 }
 *              while (v0 < a1, unsigned); return v0. So it returns a0 + 16 * max(1, ceil((a1 - a0)
 *              / 16)): a0's own alignment is kept (it is NOT rounded to a line address), and one
 *              step is taken even when a1 <= a0 (do-while).
 *   callers  : six sites (0x800104F0, 0x8001230C, 0x80012834, 0x80012AB0, 0x80012B90, 0x80012D90)
 *              use it as a high-water mark, not as a write cursor: a0 = the stored mark
 *              (*0x8003803C for the 12-byte DMA request list, *0x80038034 for the buffer written
 *              in 0x50-byte records), a1 = the end of the entry they are about to write (their
 *              separate write cursor + 12 / + 0x50), and the result is stored back into the same
 *              mark, so the next call only creates the lines past it.
 *   host     : no RDRAM effect (the RDRAM mirror has no cache). On the N64 a created line holds
 *              stale data until the CPU writes it; the callers write the entry right after, and the
 *              host writes RDRAM directly, so there is nothing to model. Only the return value
 *              is observable.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
u32 pp_dcache_create_dirty_range(u32 a0, u32 a1)
{
    u32 v0 = a0;
    do {
        v0 += 16;          /* cache 0xD, -0x10(v0) */
    } while (v0 < a1);
    return v0;
}

PPRet pp_thunk_dcache_create_dirty_range(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_dcache_create_dirty_range(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dcache_create_dirty_range = { "dcache_create_dirty_range", 0x8002C5E0u, "ii", 'i', 32, pp_thunk_dcache_create_dirty_range, 'o' };
