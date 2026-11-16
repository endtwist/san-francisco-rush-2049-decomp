/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : model_transform_setup
 *   ROM addr : 0x8008B0D8   size: 404 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/model_transform_setup.c (byte-matched; lock src/blob/model_transform_setup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/model_transform_setup.c (see docs/058). */
#include "pp_rt.h"

void pp_model_transform_setup(s32 a, s32 mode, u32 v);

/* model_transform_setup @ 0x8008B0D8: mechanically ported by port.py */
void pp_model_transform_setup(s32 a, s32 mode, u32 v)
{
    {
        s32 t;
        s32 c;
        if ((mode == 1))
            {
                (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) & (~((((v << 8)) | 2147483648u)))));
                if ((a < 0))
                    ;
                (t = (s32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(a) * 68u) + 22 /*.child*/))))));
                if ((t != (-1)))
                    pp_model_transform_setup(t, 2, v);
            }
        else
            if ((mode == 0))
                {
                    (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                    pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) & (~((((v << 8)) | 2147483648u)))));
                }
            else
                if ((mode == 0))
                    {
                        (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                        pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(((t & 2147483647)))) | ((v << 8))));
                    }
                else
                    if ((mode == 2))
                        {
                            do
                                {
                                    (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                                    pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) & (~((((v << 8)) | 2147483648u)))));
                                    if ((a < 0))
                                        ;
                                    (c = (s32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(a) * 68u) + 22 /*.child*/))))));
                                    if ((c != (-1)))
                                        pp_model_transform_setup(c, 2, v);
                                    (a = (s32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(a) * 68u) + 24 /*.sibling*/))))));
                                }
                            while ((a != (-1)));
                        }
    }
}

PPRet pp_thunk_model_transform_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_model_transform_setup((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_model_transform_setup = { "model_transform_setup", 0x8008B0D8u, "iii", 'v', 32, pp_thunk_model_transform_setup, 'g' };
