/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E5D64
 *   ROM addr : 0x800E5D64   size: 1296 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800E5D64.c (byte-matched; lock src/blob/func_800E5D64.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E5D64.c (see docs/058). */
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
        if ((pp_ld_u32((0x80152698u + (u32)(idx) * 4u)) == ((u32)(0))))
            {
                return 0;
            }
        (s = (u32)(pp_ld_u32(pp_ld_u32((pp_ld_u32((pp_ld_u32((0x80152698u + (u32)(idx) * 4u)) + 0 /*ReplaySlot.owner*/)) + 40 /*ReplayOwner.stream*/)))));
        if ((((s32)(pp_ld_s8((s + 5 /*ReplayStream.mode*/)))) == 0))
            {
                return 0;
            }
        if ((((s32)(pp_ld_s8((s + 5 /*ReplayStream.mode*/)))) > 0))
            {
                pp_st_f32(out, pp_ld_f32((s + 52 /*ReplayStream.dt*/)));
                if (((pp_ld_f32(0x8002AFB8u) != pp_ld_f32((s + 52 /*ReplayStream.dt*/))) && (0x1.47ae140000000p-6f == pp_ld_f32((s + 52 /*ReplayStream.dt*/)))))
                    {
                        if ((pp_rem_s32((((pp_ld_s32(0x80143FF4u) >= 0) ? pp_ld_s32(0x80143FF4u) : (-pp_ld_s32(0x80143FF4u)))), 6) == 2))
                            {
                                return (-1);
                            }
                    }
                if ((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) == pp_ld_u32((s + 84 /*ReplayStream.count*/))))
                    {
                        pp_st_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1842 /*Model.flagA*/), ((s8)(0)));
                        pp_st_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1841 /*Model.flagB*/), ((s8)(0)));
                        pp_st_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1824 /*Model.steer*/), 0x0.0p+0f);
                        pp_st_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1836 /*Model.gas*/), 0x0.0p+0f);
                        pp_st_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1832 /*Model.brake*/), 0x0.0p+0f);
                    }
                else
                    {
                        pp_st_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1840 /*Model.gear*/), ((s8)((((s32)(((s8)(((((s32)(pp_ld_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(pp_ld_u32((s + 80 /*ReplayStream.pos*/))) * 1u)))) & 7)))))) - 1))));
                        pp_st_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1842 /*Model.flagA*/), ((s8)((((((s32)(pp_ld_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(pp_ld_u32((s + 80 /*ReplayStream.pos*/))) * 1u)))) & 8)) >> 3))));
                        pp_st_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1841 /*Model.flagB*/), ((s8)((((((s32)(pp_ld_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(pp_ld_u32((s + 80 /*ReplayStream.pos*/))) * 1u)))) & 16)) >> 4))));
                        pp_st_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1824 /*Model.steer*/), (((f32)(pp_ld_s8(((((u32)(pp_ld_u32((s + 76 /*ReplayStream.data*/))))) + (u32)((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) + pp_ld_u32((s + 84 /*ReplayStream.count*/)))) * 1u)))) / ((f32)(127))));
                        pp_st_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1836 /*Model.gas*/), (((f32)(((((s32)(pp_ld_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) + pp_ld_u32((s + 84 /*ReplayStream.count*/))) + pp_ld_u32((s + 84 /*ReplayStream.count*/)))) * 1u)))) >> 4)))) / 0x1.e000000000000p+3f));
                        pp_st_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1832 /*Model.brake*/), (((f32)(((((s32)(pp_ld_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) + pp_ld_u32((s + 84 /*ReplayStream.count*/))) + pp_ld_u32((s + 84 /*ReplayStream.count*/)))) * 1u)))) & 15)))) / 0x1.e000000000000p+3f));
                        ({ u32 _t1 = (s + 80 /*ReplayStream.pos*/); u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 1); pp_st_u32(_t1, _n); _o; });
                    }
                if (((pp_ld_f32(0x8002AFB8u) != pp_ld_f32((s + 52 /*ReplayStream.dt*/))) && (0x1.1111120000000p-6f == pp_ld_f32((s + 52 /*ReplayStream.dt*/)))))
                    {
                        if ((pp_rem_s32((((pp_ld_s32(0x80143FF4u) >= 0) ? pp_ld_s32(0x80143FF4u) : (-pp_ld_s32(0x80143FF4u)))), 5) == 2))
                            {
                                return 1;
                            }
                    }
                return 0;
            }
        else
            {
                if (pp_ld_s8(((0x80152818u + (u32)(idx) * 952u) + 239 /*Car.locked*/)))
                    {
                        return 0;
                    }
                if ((!((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) < pp_ld_u32((s + 84 /*ReplayStream.count*/))))))
                    {
                        return 0;
                    }
                pp_st_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(pp_ld_u32((s + 80 /*ReplayStream.pos*/))) * 1u), ((u8)(((((((s32)(pp_ld_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1840 /*Model.gear*/)))) + 1)) | ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1842 /*Model.flagA*/)))) * 8))) | ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1841 /*Model.flagB*/)))) * 16))))));
                if (((pp_ld_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1824 /*Model.steer*/)) * 0x1.fc00000000000p+6f) < 0x0.0p+0f))
                    {
                        (f = (f32)(((pp_ld_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1824 /*Model.steer*/)) * 0x1.fc00000000000p+6f) - 0x1.0000000000000p-1f)));
                    }
                else
                    {
                        (f = (f32)(((pp_ld_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1824 /*Model.steer*/)) * 0x1.fc00000000000p+6f) + 0x1.0000000000000p-1f)));
                    }
                pp_st_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) + pp_ld_u32((s + 84 /*ReplayStream.count*/)))) * 1u), ((u8)(pp_f2i_s32(f))));
                pp_st_u8((pp_ld_u32((s + 76 /*ReplayStream.data*/)) + (u32)(((pp_ld_u32((s + 80 /*ReplayStream.pos*/)) + pp_ld_u32((s + 84 /*ReplayStream.count*/))) + pp_ld_u32((s + 84 /*ReplayStream.count*/)))) * 1u), ((u8)((((((s32)(pp_f2i_u8((((pp_ld_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1836 /*Model.gas*/)) * 0x1.e000000000000p+3f) + 0x1.0000000000000p-1f))))) * 16)) | ((s32)(pp_f2i_u8((((pp_ld_f32(((0x8014A250u + (u32)(idx) * 2056u) + 1832 /*Model.brake*/)) * 0x1.e000000000000p+3f) + 0x1.0000000000000p-1f)))))))));
                ({ u32 _t2 = (s + 80 /*ReplayStream.pos*/); u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 1); pp_st_u32(_t2, _n); _o; });
                return 0;
            }
    }
}

PPRet pp_thunk_func_800E5D64(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800E5D64((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E5D64 = { "func_800E5D64", 0x800E5D64u, "ii", 'i', 32, pp_thunk_func_800E5D64, 'g' };
