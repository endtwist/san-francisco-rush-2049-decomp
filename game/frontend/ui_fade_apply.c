/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : ui_fade_apply
 *   ROM addr : 0x8008A38C   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/func_8008A38C.c (byte-matched; lock src/blob/func_8008A38C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/ui_fade_apply.c (see docs/058). */
#include "pp_rt.h"

void pp_ui_fade_apply(u16 arg0);

/* ui_fade_apply @ 0x8008A38C: mechanically ported by port.py */
void pp_ui_fade_apply(u16 arg0)
{
    {
        if (pp_ld_u8(0x8011EACCu + 3 /*.d*/) != arg0)
            {
                pp_st_u8(0x8011EACCu + 3 /*.d*/, (u8)arg0);
                pp_st_s32(0x8012E6D0u, 0);
            }
        pp_call_v(0x8008A148u, "iiii", "ui_palette_set", 4, pp_ai(0x8011EACCu), pp_ai(4), pp_ai(1), pp_ai(0));
        pp_call_v(0x800878E0u, "i", "ui_draw_flags_set", 1, pp_ai(32));
    }
}

PPRet pp_thunk_ui_fade_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_fade_apply((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_fade_apply = { "ui_fade_apply", 0x8008A38Cu, "i", 'v', 32, pp_thunk_ui_fade_apply, 'g' };
