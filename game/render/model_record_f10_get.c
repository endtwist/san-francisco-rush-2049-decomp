/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : model_record_f10_get
 *   ROM addr : 0x800ABB58   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800ABB58.c (byte-matched; lock src/blob/func_800ABB58.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/model_record_f10_get.c (see docs/058). */
#include "pp_rt.h"

f32 pp_model_record_f10_get(s32 arg0);

/* model_record_f10_get @ 0x800ABB58: mechanically ported by port.py */
f32 pp_model_record_f10_get(s32 arg0)
{
    {
        s32 idx;
        s32 sub;
        u32 e;
        idx = arg0 >> 10;
        if (idx >= pp_ld_u8(0x80140BDCu))
            {
                return 0.0f;
            }
        e = 0x801161F4u + (u32)(idx * 8) * 1u;
        sub = arg0 & 1023;
        if (sub >= pp_ld_s32(e + 4 /*.count*/))
            {
                return 0.0f;
            }
        return pp_ld_f32(pp_ld_u32(e + 0 /*.ptr*/) + (u32)(sub * 88) * 1u + 16 * 1u);
    }
}

PPRet pp_thunk_model_record_f10_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_model_record_f10_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_model_record_f10_get = { "model_record_f10_get", 0x800ABB58u, "i", 'f', 32, pp_thunk_model_record_f10_get, 'g' };
