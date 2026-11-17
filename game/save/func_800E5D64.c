/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E5D64
 *   ROM addr : 0x800E5D64   size: 1296 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800E5D64.c (byte-matched; lock src/blob/func_800E5D64.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/func_800E5D64.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800E5D64(s32 idx, u32 out);

/* func_800E5D64 @ 0x800E5D64: mechanically ported by port.py */
s32 pp_func_800E5D64(s32 idx, u32 out)
{
    {
        u32 s;
        f32 f;
        pp_st_f32(out, pp_ld_f32(0x8002AFB8u));
        if (pp_ld_s8(0x80114738u))
            {
                return 0;
            }
        if (pp_ld_u32(0x80152698u + (u32)idx * 4u) == 0)
            {
                return 0;
            }
        s = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80152698u + (u32)idx * 4u) + 0 /*ReplaySlot.owner*/) + 40 /*ReplayOwner.stream*/));
        if (pp_ld_s8(s + 5 /*ReplayStream.mode*/) == 0)
            {
                return 0;
            }
        if (pp_ld_s8(s + 5 /*ReplayStream.mode*/) > 0)
            {
                pp_st_f32(out, pp_ld_f32(s + 52 /*ReplayStream.dt*/));
                if (pp_ld_f32(0x8002AFB8u) != pp_ld_f32(s + 52 /*ReplayStream.dt*/) && 0.02f == pp_ld_f32(s + 52 /*ReplayStream.dt*/))
                    {
                        if (pp_rem_s32(pp_ld_s32(0x80143FF4u) >= 0 ? pp_ld_s32(0x80143FF4u) : -pp_ld_s32(0x80143FF4u), 6) == 2)
                            {
                                return -1;
                            }
                    }
                if (pp_ld_u32(s + 80 /*ReplayStream.pos*/) == pp_ld_u32(s + 84 /*ReplayStream.count*/))
                    {
                        pp_st_s8(0x8014A250u + (u32)idx * 2056u + 1842 /*Model.flagA*/, 0);
                        pp_st_s8(0x8014A250u + (u32)idx * 2056u + 1841 /*Model.flagB*/, 0);
                        pp_st_f32(0x8014A250u + (u32)idx * 2056u + 1824 /*Model.steer*/, 0.0f);
                        pp_st_f32(0x8014A250u + (u32)idx * 2056u + 1836 /*Model.gas*/, 0.0f);
                        pp_st_f32(0x8014A250u + (u32)idx * 2056u + 1832 /*Model.brake*/, 0.0f);
                    }
                else
                    {
                        pp_st_s8(0x8014A250u + (u32)idx * 2056u + 1840 /*Model.gear*/, (s8)((s8)(pp_ld_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + pp_ld_u32(s + 80 /*ReplayStream.pos*/) * 1u) & 7) - 1));
                        pp_st_s8(0x8014A250u + (u32)idx * 2056u + 1842 /*Model.flagA*/, (s8)((pp_ld_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + pp_ld_u32(s + 80 /*ReplayStream.pos*/) * 1u) & 8) >> 3));
                        pp_st_s8(0x8014A250u + (u32)idx * 2056u + 1841 /*Model.flagB*/, (s8)((pp_ld_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + pp_ld_u32(s + 80 /*ReplayStream.pos*/) * 1u) & 16) >> 4));
                        pp_st_f32(0x8014A250u + (u32)idx * 2056u + 1824 /*Model.steer*/, (f32)pp_ld_s8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + (pp_ld_u32(s + 80 /*ReplayStream.pos*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/)) * 1u) / (f32)127);
                        pp_st_f32(0x8014A250u + (u32)idx * 2056u + 1836 /*Model.gas*/, (f32)(pp_ld_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + (pp_ld_u32(s + 80 /*ReplayStream.pos*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/)) * 1u) >> 4) / 15.0f);
                        pp_st_f32(0x8014A250u + (u32)idx * 2056u + 1832 /*Model.brake*/, (f32)(pp_ld_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + (pp_ld_u32(s + 80 /*ReplayStream.pos*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/)) * 1u) & 15) / 15.0f);
                        pp_st_u32(s + 80 /*ReplayStream.pos*/, pp_ld_u32(s + 80 /*ReplayStream.pos*/) + 1);
                    }
                if (pp_ld_f32(0x8002AFB8u) != pp_ld_f32(s + 52 /*ReplayStream.dt*/) && 0.016666668f == pp_ld_f32(s + 52 /*ReplayStream.dt*/))
                    {
                        if (pp_rem_s32(pp_ld_s32(0x80143FF4u) >= 0 ? pp_ld_s32(0x80143FF4u) : -pp_ld_s32(0x80143FF4u), 5) == 2)
                            {
                                return 1;
                            }
                    }
                return 0;
            }
        else
            {
                if (pp_ld_s8(0x80152818u + (u32)idx * 952u + 239 /*Car.locked*/))
                    {
                        return 0;
                    }
                if (!(pp_ld_u32(s + 80 /*ReplayStream.pos*/) < pp_ld_u32(s + 84 /*ReplayStream.count*/)))
                    {
                        return 0;
                    }
                pp_st_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + pp_ld_u32(s + 80 /*ReplayStream.pos*/) * 1u, (u8)((pp_ld_s8(0x8014A250u + (u32)idx * 2056u + 1840 /*Model.gear*/) + 1) | (pp_ld_s8(0x8014A250u + (u32)idx * 2056u + 1842 /*Model.flagA*/) * 8) | (pp_ld_s8(0x8014A250u + (u32)idx * 2056u + 1841 /*Model.flagB*/) * 16)));
                if (pp_ld_f32(0x8014A250u + (u32)idx * 2056u + 1824 /*Model.steer*/) * 127.0f < 0.0f)
                    {
                        f = pp_ld_f32(0x8014A250u + (u32)idx * 2056u + 1824 /*Model.steer*/) * 127.0f - 0.5f;
                    }
                else
                    {
                        f = pp_ld_f32(0x8014A250u + (u32)idx * 2056u + 1824 /*Model.steer*/) * 127.0f + 0.5f;
                    }
                pp_st_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + (pp_ld_u32(s + 80 /*ReplayStream.pos*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/)) * 1u, (u8)pp_f2i_s32(f));
                pp_st_u8(pp_ld_u32(s + 76 /*ReplayStream.data*/) + (pp_ld_u32(s + 80 /*ReplayStream.pos*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/) + pp_ld_u32(s + 84 /*ReplayStream.count*/)) * 1u, (u8)((pp_f2i_u8(pp_ld_f32(0x8014A250u + (u32)idx * 2056u + 1836 /*Model.gas*/) * 15.0f + 0.5f) * 16) | pp_f2i_u8(pp_ld_f32(0x8014A250u + (u32)idx * 2056u + 1832 /*Model.brake*/) * 15.0f + 0.5f)));
                pp_st_u32(s + 80 /*ReplayStream.pos*/, pp_ld_u32(s + 80 /*ReplayStream.pos*/) + 1);
                return 0;
            }
    }
}

PPRet pp_thunk_func_800E5D64(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800E5D64((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E5D64 = { "func_800E5D64", 0x800E5D64u, "ii", 'i', 32, pp_thunk_func_800E5D64, 'g' };
