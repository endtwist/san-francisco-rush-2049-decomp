/*
 * dcache_create_dirty_range — walks a range in 16-byte cache lines, creating each line dirty.
 *
 * Starts at a0 and, in a do-while loop, adds 16 and issues the MIPS "create dirty
 * exclusive" data-cache operation on the line just passed, until the pointer reaches a1.
 * It returns a0 + 16 * max(1, ceil((a1 - a0) / 16)): a0 keeps its own alignment, and one step
 * is taken even when a1 <= a0. The audio engine calls it with a stored high-water mark
 * as a0 and the end of the entry it is about to write as a1, then stores the result back
 * as the new mark.
 * In the port there is no cache, so it has no effect on RDRAM and only the return
 * value matters.
 *
 * ROM: 0x8002C5E0 (28 bytes)
 */
#include "pp_rt.h"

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
