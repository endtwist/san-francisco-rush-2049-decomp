/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : debris_object_update
 *   ROM addr : 0x8010E4E4   size: 432 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E4E4.c (byte-matched; lock src/blob/func_8010E4E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/debris_object_update.c (see docs/058). */
#include "pp_rt.h"

static void pp_debris_remove(u32 obj, u32 m, u32 k);
void pp_debris_object_update(u32 obj, s16 mode);

static /* debris_remove @ 0x00000000: mechanically ported by port.py */
void pp_debris_remove(u32 obj, u32 m, u32 k)
{
    {
        if (pp_ld_u16(k + 18 /*Kind.flags*/) & 8192)
            {
                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(m + 14 /*Model.id*/)), pp_ai(0), pp_ai(0));
            }
        pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80143FC8u), pp_ai(m));
        pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(obj), pp_ai(1));
    }
}

/* debris_object_update @ 0x8010E4E4: mechanically ported by port.py */
void pp_debris_object_update(u32 obj, s16 mode)
{
    PP_FRAME(_fp, 40);
    {
        u32 p;
        u32 m;
        u32 v;
        s16 i;
        if (mode == 0)
            {
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(obj), pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x801170FCu) != 0)
            {
                return;
            }
        m = pp_ld_u32(obj + 12 /*Obj.model*/);
        p = pp_ld_u32(m + 108 /*Model.phys*/);
        v = p + 12 /*Phys.V*/;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(v + (u32)i * 4u, pp_ld_f32(v + (u32)i * 4u) + pp_ld_f32(0x80121DDCu + (u32)i * 4u) * 0.15f);
                pp_st_f32(m + 56 /*Model.RWR*/ + (u32)i * 4u, pp_ld_f32(m + 56 /*Model.RWR*/ + (u32)i * 4u) + (pp_ld_f32(v + (u32)i * 4u) + pp_ld_f32(0x80121DDCu + (u32)i * 4u) * 0.15f));
            }
        pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(p + 0 /*Phys.W*/ + 0 * 4u) * pp_ld_f32(0x8002EB94u));
        pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(p + 0 /*Phys.W*/ + 1 * 4u) * pp_ld_f32(0x8002EB94u));
        pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(p + 0 /*Phys.W*/ + 2 * 4u) * pp_ld_f32(0x8002EB94u));
        pp_call_v(0x800D03DCu, "ii", "rotateuv", 2, pp_ai(_fp + 24), pp_ai(m + 20 /*Model.UV*/));
        pp_st_f32(obj + 16 /*Obj.timer*/, pp_ld_f32(obj + 16 /*Obj.timer*/) - pp_ld_f32(0x8002EB94u));
        if (pp_ld_f32(obj + 16 /*Obj.timer*/) <= 0.0f)
            {
                pp_debris_remove(obj, m, 0x80117530u + (u32)pp_ld_s16(m + 16 /*Model.type*/) * 48u);
            }
    }
}

PPRet pp_thunk_debris_object_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_debris_object_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_debris_object_update = { "debris_object_update", 0x8010E4E4u, "ii", 'v', 32, pp_thunk_debris_object_update, 'g' };
