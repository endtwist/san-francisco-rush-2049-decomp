/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_lerp_position
 *   ROM addr : 0x800BB834   size: 380 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_lerp_position.c (byte-matched; lock src/blob/camera_lerp_position.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_lerp_position.c (see docs/058). */
#include "pp_rt.h"

static void pp_pool_init(u32 p, u32 mem, s32 count, s32 size);
void pp_camera_lerp_position(s32 arg0);

static /* pool_init @ 0x00000000: mechanically ported by port.py */
void pp_pool_init(u32 p, u32 mem, s32 count, s32 size)
{
    {
        pp_st_u32((p + 12 /*.mem*/), ((u32)(mem)));
        pp_st_s32((p + 4 /*.count*/), count);
        pp_st_s32((p + 8 /*.size*/), size);
        pp_st_u8((p + 0 /*.b0*/), ((u8)(0)));
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai((u32)(p)));
    }
}

/* camera_lerp_position @ 0x800BB834: mechanically ported by port.py */
void pp_camera_lerp_position(s32 arg0)
{
    {
        s16 i;
        pp_pool_init(0x80143FC8u, ((u32)(0x8014D280u)), 130, 112);
        pp_st_s8(0x80150DD0u, pp_ld_s8(0x80114650u));
        pp_call_v(0x800BB7F4u, "", "func_800BB7F4", 0);
        pp_st_s32(0x80150B64u, 0);
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 8); (i++))
            {
                pp_st_u8((0x80150E28u + (u32)(i) * 1u), ((u8)(0)));
            }
        pp_st_s32(0x80151408u, 0);
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 4); (i++))
            {
                pp_st_s32((((0x80151528u + (u32)(i) * 20u) + 0 /*.w*/) + (u32)(0) * 4u), 0);
                pp_st_s32((((0x80151528u + (u32)(i) * 20u) + 0 /*.w*/) + (u32)(1) * 4u), 0);
                pp_st_s32((((0x80151528u + (u32)(i) * 20u) + 0 /*.w*/) + (u32)(2) * 4u), 0);
                pp_st_s32((((0x80151528u + (u32)(i) * 20u) + 0 /*.w*/) + (u32)(3) * 4u), 0);
                pp_st_s32((((0x80151528u + (u32)(i) * 20u) + 0 /*.w*/) + (u32)(4) * 4u), 0);
            }
        if ((pp_ld_s32(0x8014A110u) == 6))
            {
                if ((((s32)(pp_ld_s8(0x80150DD0u))) == 0))
                    {
                        pp_st_u32(0x80151A70u, pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(120))));
                    }
                pp_st_u8((0x80150E28u + (u32)(5) * 1u), ((u8)(16)));
                pp_call_v(0x803914A8u, "", "func_803914A8", 0);
                pp_pool_init(0x80151AA8u, pp_ld_u32(0x80151A70u), 15, 8);
            }
        pp_st_s32(0x80150F78u, 0);
        ({ u32 _t1 = 0x80151688u; pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) * (s32)(0))); });
        pp_st_s32(0x801515F0u, 0);
        ({ u32 _t2 = 0x80151964u; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) * (s32)(0))); });
        pp_st_s32(0x80151610u, 0);
    }
}

PPRet pp_thunk_camera_lerp_position(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_lerp_position((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_camera_lerp_position = { "camera_lerp_position", 0x800BB834u, "i", 'v', 32, pp_thunk_camera_lerp_position, 'g' };
