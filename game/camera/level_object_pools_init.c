/*
 * level_object_pools_init — initialises the object and effect pools for a race.
 *
 * Sets up the 130-entry pool of 112-byte entries at 0x80143FC8 (memory at
 * 0x8014D280) with pool_init, copies the byte 0x80114650 to 0x80150DD0, clears
 * the camera list (camera_list_clear), the byte table 0x80150E28 and several
 * counters. In mode 6 with 0x80150DD0 clear it allocates 120 bytes from the heap,
 * calls func_803914A8 and sets up a 15-entry pool of 8-byte entries at
 * 0x80151AA8. pool_init fills a pool header (memory, count, entry size) and
 * builds its free list.
 *
 * ROM: 0x800BB834 (380 bytes)  level_object_pools_init
 * ROM: none (C helper)  pool_init
 */
#include "pp_rt.h"

static void pp_pool_init(u32 p, u32 mem, s32 count, s32 size);
void pp_level_object_pools_init(s32 arg0);

static /* pool_init @ 0x00000000 */
void pp_pool_init(u32 p, u32 mem, s32 count, s32 size)
{
    {
        pp_st_u32(p + 12 /*.mem*/, mem);
        pp_st_s32(p + 4 /*.count*/, count);
        pp_st_s32(p + 8 /*.size*/, size);
        pp_st_u8(p + 0 /*.b0*/, 0);
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai(p));
    }
}

/* level_object_pools_init @ 0x800BB834 */
void pp_level_object_pools_init(s32 arg0)
{
    {
        s16 i;
        pp_pool_init(0x80143FC8u, 0x8014D280u, 130, 112);
        pp_st_s8(0x80150DD0u, pp_ld_s8(0x80114650u));
        pp_call_v(0x800BB7F4u, "", "camera_list_clear", 0);
        pp_st_s32(0x80150B64u, 0);
        for (i = 0; i < 8; i++)
            {
                pp_st_u8(0x80150E28u + (u32)i * 1u, 0);
            }
        pp_st_s32(0x80151408u, 0);
        for (i = 0; i < 4; i++)
            {
                pp_st_s32(0x80151528u + (u32)i * 20u + 0 /*.w*/ + 0 * 4u, 0);
                pp_st_s32(0x80151528u + (u32)i * 20u + 0 /*.w*/ + 1 * 4u, 0);
                pp_st_s32(0x80151528u + (u32)i * 20u + 0 /*.w*/ + 2 * 4u, 0);
                pp_st_s32(0x80151528u + (u32)i * 20u + 0 /*.w*/ + 3 * 4u, 0);
                pp_st_s32(0x80151528u + (u32)i * 20u + 0 /*.w*/ + 4 * 4u, 0);
            }
        if (pp_ld_s32(0x8014A110u) == 6)
            {
                if (pp_ld_s8(0x80150DD0u) == 0)
                    {
                        pp_st_u32(0x80151A70u, pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai(120)));
                    }
                pp_st_u8(0x80150E28u + 5 * 1u, 16);
                pp_call_v(0x803914A8u, "", "func_803914A8", 0);
                pp_pool_init(0x80151AA8u, pp_ld_u32(0x80151A70u), 15, 8);
            }
        pp_st_s32(0x80150F78u, 0);
        pp_st_s32(0x80151688u, pp_ld_s32(0x80151688u) * 0);
        pp_st_s32(0x801515F0u, 0);
        pp_st_s32(0x80151964u, pp_ld_s32(0x80151964u) * 0);
        pp_st_s32(0x80151610u, 0);
    }
}

PPRet pp_thunk_level_object_pools_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_level_object_pools_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_level_object_pools_init = { "level_object_pools_init", 0x800BB834u, "i", 'v', 32, pp_thunk_level_object_pools_init, 'g' };
