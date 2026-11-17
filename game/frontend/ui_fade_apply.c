/*
 * ui_fade_apply — applies the screen fade value to the 2D palette.
 *
 * Stores arg0 into the alpha byte of the fade colour 0x8011EACC (clearing the image cache 0x8012E6D0 when it changed), sets the palette from it with
 * ui_palette_set (mode 4) and sets 2D draw flag 0x20.
 *
 * ROM: 0x8008A38C (88 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_ui_fade_apply(u16 arg0);

void pp_ui_fade_apply(u16 arg0)
{
    {
        if (pp_ld_u8(0x8011EACCu + 3 /*.d*/) != arg0)
            {
                pp_st_u8(0x8011EACCu + 3 /*.d*/, (u8)arg0);
                pp_st_s32(0x8012E6D0u, 0);
            }
        ui_palette_set(0x8011EACCu, 4, 1, 0);
        ui_draw_flags_set(32);
    }
}

PPRet pp_thunk_ui_fade_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_fade_apply((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_fade_apply = { "ui_fade_apply", 0x8008A38Cu, "i", 'v', 32, pp_thunk_ui_fade_apply, 'g' };
