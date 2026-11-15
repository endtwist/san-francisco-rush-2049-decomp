/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B78F0
 *   ROM addr : 0x800B78F0   size: 336 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B78F0.c (byte-matched; lock src/blob/func_800B78F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B78F0.c (see docs/058). */
#include "pp_rt.h"

u8 pp_func_800B78F0(s32 index, s32 lane);

/* func_800B78F0 @ 0x800B78F0: mechanically ported by port.py */
u8 pp_func_800B78F0(s32 index, s32 lane)
{
    {
        s32 mode = (s32)(((s32)(pp_ld_s8(0x8014978Cu))));
        u32 bits;
        if (((mode >= 0) && (mode < 6)))
            {
                u32 player = (u32)((0x8014A118u + (u32)(index) * 76u));
                u32 resource;
                u32 record;
                if ((pp_ld_u32((player + 72 /*Player.handle*/)) == ((u32)(0))))
                    pp_st_u32((player + 72 /*Player.handle*/), ((u32)((0x80146150u + (u32)(pp_ld_u8((player + 1 /*Player.selector*/))) * 4u))));
                (resource = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((player + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/))));
                if ((resource == ((u32)(0))))
                    return ((u8)(16));
                (record = (u32)(((u32)(((u32)((((u32)(pp_ld_u32((resource + 0 /*Resource.data*/))) + (u32)(140) * 1u))))) + (u32)(mode) * 96u)));
                (bits = (u32)(((u32)(pp_ld_u16((record + 92 /*Record96.bits*/))))));
            }
        else
            if (((mode >= 14) && (mode < 18)))
                {
                    u32 player = (u32)((0x8014A118u + (u32)(index) * 76u));
                    u32 record;
                    if ((pp_ld_u32((player + 72 /*Player.handle*/)) == ((u32)(0))))
                        pp_st_u32((player + 72 /*Player.handle*/), ((u32)((0x80146150u + (u32)(pp_ld_u8((player + 1 /*Player.selector*/))) * 4u))));
                    (record = (u32)(((u32)(((u32)((((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((player + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(396) * 1u))))) + (u32)(mode) * 64u)));
                    (bits = (u32)(((u32)(pp_ld_u16((record + 60 /*Record64.bits*/))))));
                }
            else
                (bits = (u32)(((u32)(0))));
        if ((lane != 0))
            {
                u32 mask;
                if ((lane == 1))
                    (mask = (u32)(((u32)(65280))));
                else
                    (mask = (u32)(((u32)(255))));
                (bits = (u32)((u32)bits & (u32)(mask)));
            }
        return ((u8)(pp_call_i(0x800B78A4u, "ii", "func_800B78A4", 2, pp_ai((u32)(bits)), pp_ai((u32)(((u8)(16)))))));
    }
}

PPRet pp_thunk_func_800B78F0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800B78F0((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B78F0 = { "func_800B78F0", 0x800B78F0u, "ii", 'i', 8, pp_thunk_func_800B78F0, 'g' };
