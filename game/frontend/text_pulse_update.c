/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_pulse_update
 *   ROM addr : 0x800947F0   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800947F0.c (byte-matched; lock src/blob/func_800947F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_pulse_update.c (see docs/058). */
#include "pp_rt.h"

void pp_text_pulse_update(void);

/* text_pulse_update @ 0x800947F0: mechanically ported by port.py */
void pp_text_pulse_update(void)
{
    {
        f32 t;
        f32 u;
        pp_st_f32(0x80118E30u, pp_ld_f32(0x80118E30u) + pp_ld_f32((u32)(s32)0x8002EB94u));
        t = pp_ld_f32(0x80118E30u);
        pp_st_f32(0x8017A630u, t + t);
        u = pp_ld_f32(0x8017A630u);
        pp_st_f32(0x8017A630u, u - (f32)pp_f2i_s32(u));
        u = pp_ld_f32(0x8017A630u);
        if (u > 0.5f)
            {
                pp_st_f32(0x8017A630u, 1.0f - u);
                u = pp_ld_f32(0x8017A630u);
            }
        pp_st_f32(0x8017A630u, u + u);
    }
}

PPRet pp_thunk_text_pulse_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_pulse_update();
    return r;
}
const PPPortInfo pp_info_text_pulse_update = { "text_pulse_update", 0x800947F0u, "", 'v', 32, pp_thunk_text_pulse_update, 'g' };
