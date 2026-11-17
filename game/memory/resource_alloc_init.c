/*
 * resource_alloc_init — allocates a locked block from the default heap.
 *
 * Calls heap_alloc on the default heap (heap 0) for arg0 bytes, then locks the
 * block with heap_block_use_count_adjust(block, 0), and returns the payload address.
 * The second argument is ignored.
 *
 * ROM: 0x8010FC80 (64 bytes)
 */
#include "pp_rt.h"

u32 pp_resource_alloc_init(s32 arg0, s32 arg1);

/* resource_alloc_init @ 0x8010FC80 */
u32 pp_resource_alloc_init(s32 arg0, s32 arg1)
{
    {
        u32 temp_v0;
        temp_v0 = pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai((u32)arg0));
        pp_call_v(0x800962D4u, "ii", "heap_block_use_count_adjust", 2, pp_ai(temp_v0), pp_ai(0));
        return temp_v0;
    }
}

PPRet pp_thunk_resource_alloc_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_resource_alloc_init((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_resource_alloc_init = { "resource_alloc_init", 0x8010FC80u, "ii", 'i', 32, pp_thunk_resource_alloc_init, 'g' };
