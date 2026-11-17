/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : screen_fade_set
 *   ROM addr : 0x800ED66C   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800ED66C.c (byte-matched; lock src/blob/func_800ED66C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/screen_fade_set.c (see docs/058). */
#include "pp_rt.h"

void pp_screen_fade_set(f32 x);

/* screen_fade_set @ 0x800ED66C: mechanically ported by port.py */
void pp_screen_fade_set(f32 x)
{
    {
        pp_st_f32(0x80114748u, x);
        if (x < 0.0f || x >= 255.0f)
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) & (u32)~32);
            }
        else
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) | 32);
                pp_call_v(0x8008A38Cu, "i", "ui_fade_apply", 1, pp_ai((u16)pp_f2i_u32(x)));
            }
    }
}

PPRet pp_thunk_screen_fade_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_screen_fade_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_screen_fade_set = { "screen_fade_set", 0x800ED66Cu, "f", 'v', 32, pp_thunk_screen_fade_set, 'g' };
