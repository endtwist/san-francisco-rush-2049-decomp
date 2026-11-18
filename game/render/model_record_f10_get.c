/*
 * model_record_f10_get — reads the float at offset 16 of a model record.
 *
 * `arg0` selects the record as in model_part_set (list = arg0 >> 10, below the
 * list count byte 0x80140BDC; index = arg0 & 1023 below that list's count).
 * Returns 0.0 for an out-of-range id.
 *
 * ROM: 0x800ABB58 (120 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

f32 pp_model_record_f10_get(s32 arg0);

f32 pp_model_record_f10_get(s32 arg0)
{
    {
        s32 idx;
        s32 sub;
        u32 e;
        idx = arg0 >> 10;
        if (idx >= LD(g_lang))
            {
                return 0.0f;
            }
        e = 0x801161F4u + (u32)(idx * 8) * 1u;
        sub = arg0 & 1023;
        if (sub >= LDR(results_menu_x, e, count))
            {
                return 0.0f;
            }
        return pp_ld_f32(LDR(results_menu_x, e, ptr) + (u32)(sub * 88) * 1u + 16 * 1u);
    }
}

PPRet pp_thunk_model_record_f10_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_model_record_f10_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_model_record_f10_get = { "model_record_f10_get", 0x800ABB58u, "i", 'f', 32, pp_thunk_model_record_f10_get, 'g' };
