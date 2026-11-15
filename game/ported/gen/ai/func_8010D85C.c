/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010D85C
 *   ROM addr : 0x8010D85C   size: 368 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010D85C.c (byte-matched; lock src/blob/func_8010D85C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010D85C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010D85C(u32 obj, s16 mode);

/* NOTE: string "_OFF": 22 copies in the image; the retail code of func_8010D85C addresses 0x80121DA8 */

/* NOTE: string "GRN": 9 copies in the image; the retail code of func_8010D85C addresses 0x80121DA4 */

/* NOTE: string "BLU" located in dump at 0x80121DA0 */

/* func_8010D85C @ 0x8010D85C: mechanically ported by port.py */
void pp_func_8010D85C(u32 obj, s16 mode)
{
    PP_FRAME(_fp, 24);
    {
        u32 name;
        u32 m;
        u32 p;
        s32 i;
        s32 r;
        s32 b0;
        if ((((s32)(mode)) == 0))
            {
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(((u32)(obj)))), pp_ai((u32)(1)));
                return;
            }
        if ((pp_ld_s32(0x801170FCu) != 0))
            {
                return;
            }
        (m = (u32)(pp_ld_u32((obj + 12 /*Obj.model*/))));
        if ((!((((s32)(pp_ld_u8((m + 4 /*Model.flags*/)))) & 1))))
            {
                (name = (u32)(pp_ld_u32((m + 108 /*Model.name*/))));
                pp_st_s16((m + 90 /*Model.f5A*/), ((s16)(10)));
                if ((pp_call_i(0x800A464Cu, "ii", "func_800A464C", 2, pp_ai((u32)(name)), pp_ai((u32)(0x80121DA0u))) != ((u32)(0))))
                    {
                        (i = (s32)(2));
                    }
                else
                    if ((pp_call_i(0x800A464Cu, "ii", "func_800A464C", 2, pp_ai((u32)(name)), pp_ai((u32)(0x80121DA4u))) != ((u32)(0))))
                        {
                            (i = (s32)(1));
                        }
                    else
                        {
                            (i = (s32)(0));
                        }
                (r = (s32)(((s32)pp_call_i(0x800B0F68u, "iiiii", "sound_bank_load", 5, pp_ai((u32)(pp_ld_u32((0x80118E08u + (u32)(i) * 4u)))), pp_ai((u32)((_fp + 16))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))))), pp_ai((u32)(1))))));
                (i = (s32)(((s32)(pp_ld_s16((m + 14 /*Model.id*/))))));
                pp_st_s32(((0x8012E700u + (u32)(i) * 68u) + 56 /*Ent.sound*/), r);
                (p = (u32)(pp_call_i(0x800A464Cu, "ii", "func_800A464C", 2, pp_ai((u32)(pp_ld_u32((m + 108 /*Model.name*/)))), pp_ai((u32)(0x80121DA8u)))));
                if ((p != ((u32)(0))))
                    {
                        (i = (s32)(((s32)(((s8)(((((s32)(pp_ld_u8((p + (u32)(4) * 1u)))) - 48))))))));
                    }
                else
                    {
                        (i = (s32)(0));
                    }
                pp_st_s16((obj + 4 /*Obj.team*/), ((s16)(i)));
                ({ u32 _t1 = (m + 4 /*Model.flags*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) | (s32)(1))); });
            }
        pp_st_u32((obj + 20 /*Obj.fn*/), 0x80094888u);
        pp_st_f32((obj + 16 /*Obj.f10*/), 0x0.0p+0f);
    }
}

PPRet pp_thunk_func_8010D85C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010D85C((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010D85C = { "func_8010D85C", 0x8010D85Cu, "ii", 'v', 32, pp_thunk_func_8010D85C, 'g' };
