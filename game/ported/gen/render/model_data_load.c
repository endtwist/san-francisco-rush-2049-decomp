/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : model_data_load
 *   ROM addr : 0x8008AE8C   size: 372 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/model_data_load.c (byte-matched; lock src/blob/model_data_load.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/model_data_load.c (see docs/058). */
#include "pp_rt.h"

void pp_model_data_load(s32 a, s32 mode, u32 v);

/* model_data_load @ 0x8008AE8C: mechanically ported by port.py */
void pp_model_data_load(s32 a, s32 mode, u32 v)
{
    {
        s32 t;
        s32 c;
        if ((mode == 2))
            {
                (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) | ((v << 8))));
                if ((a < 0))
                    ;
                (t = (s32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(a) * 68u) + 22 /*.child*/))))));
                if ((t != (-1)))
                    pp_model_data_load(t, 3, v);
            }
        else
            if ((mode == 0))
                {
                    (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                    pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) | 2147483648u));
                }
            else
                if ((mode == 1))
                    {
                        (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                        pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) | ((v << 8))));
                    }
                else
                    if ((mode == 3))
                        {
                            do
                                {
                                    (t = (s32)(((s32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(a))) * 68u) + 0 /*.flags*/))))));
                                    pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 0 /*.flags*/), (((u32)(t)) | ((v << 8))));
                                    if ((a < 0))
                                        ;
                                    (c = (s32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(a) * 68u) + 22 /*.child*/))))));
                                    if ((c != (-1)))
                                        pp_model_data_load(c, 3, v);
                                    (a = (s32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(a) * 68u) + 24 /*.sibling*/))))));
                                }
                            while ((a != (-1)));
                        }
    }
}

PPRet pp_thunk_model_data_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_model_data_load((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_model_data_load = { "model_data_load", 0x8008AE8Cu, "iii", 'v', 32, pp_thunk_model_data_load, 'g' };
