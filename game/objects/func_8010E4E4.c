/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010E4E4
 *   ROM addr : 0x8010E4E4   size: 432 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E4E4.c (byte-matched; lock src/blob/func_8010E4E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010E4E4.c (see docs/058). */
#include "pp_rt.h"

static void pp_debris_remove(u32 obj, u32 m, u32 k);
void pp_func_8010E4E4(u32 obj, s16 mode);

static /* debris_remove @ 0x00000000: mechanically ported by port.py */
void pp_debris_remove(u32 obj, u32 m, u32 k)
{
    {
        if ((((s32)(pp_ld_u16((k + 18 /*Kind.flags*/)))) & 8192))
            {
                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16((m + 14 /*Model.id*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
            }
        pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(((u32)(0x80143FC8u)))), pp_ai((u32)(((u32)(m)))));
        pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(((u32)(obj)))), pp_ai((u32)(1)));
    }
}

/* func_8010E4E4 @ 0x8010E4E4: mechanically ported by port.py */
void pp_func_8010E4E4(u32 obj, s16 mode)
{
    PP_FRAME(_fp, 40);
    {
        u32 p;
        u32 m;
        u32 v;
        s16 i;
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
        (p = (u32)(pp_ld_u32((m + 108 /*Model.phys*/))));
        (v = (u32)((p + 12 /*Phys.V*/)));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 3); (i++))
            {
                ({ u32 _t1 = (v + (u32)(i) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((pp_ld_f32((0x80121DDCu + (u32)(i) * 4u)) * 0x1.3333340000000p-3f)))); });
                ({ u32 _t2 = ((m + 56 /*Model.RWR*/) + (u32)(i) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)((pp_ld_f32((v + (u32)(i) * 4u)) + (pp_ld_f32((0x80121DDCu + (u32)(i) * 4u)) * 0x1.3333340000000p-3f))))); });
            }
        pp_st_f32(((_fp + 24) + (u32)(0) * 4u), (pp_ld_f32(((p + 0 /*Phys.W*/) + (u32)(0) * 4u)) * pp_ld_f32(0x8002EB94u)));
        pp_st_f32(((_fp + 24) + (u32)(1) * 4u), (pp_ld_f32(((p + 0 /*Phys.W*/) + (u32)(1) * 4u)) * pp_ld_f32(0x8002EB94u)));
        pp_st_f32(((_fp + 24) + (u32)(2) * 4u), (pp_ld_f32(((p + 0 /*Phys.W*/) + (u32)(2) * 4u)) * pp_ld_f32(0x8002EB94u)));
        pp_call_v(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai((u32)((_fp + 24))), pp_ai((u32)(((u32)((m + 20 /*Model.UV*/))))));
        ({ u32 _t3 = (obj + 16 /*Obj.timer*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)(pp_ld_f32(0x8002EB94u)))); });
        if ((pp_ld_f32((obj + 16 /*Obj.timer*/)) <= 0x0.0p+0f))
            {
                pp_debris_remove(obj, m, (0x80117530u + (u32)(pp_ld_s16((m + 16 /*Model.type*/))) * 48u));
            }
    }
}

PPRet pp_thunk_func_8010E4E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010E4E4((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010E4E4 = { "func_8010E4E4", 0x8010E4E4u, "ii", 'v', 32, pp_thunk_func_8010E4E4, 'g' };
