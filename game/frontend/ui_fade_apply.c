/*
 * ui_fade_apply — applies the screen fade value to the 2D palette.
 *
 * Stores arg0 into the alpha byte of the fade colour 0x8011EACC (clearing the image cache 0x8012E6D0 when it changed), sets the palette from it with
 * ui_palette_set (mode 4) and sets 2D draw flag 0x20.
 *
 * ROM: 0x8008A38C (88 bytes)
 * Native: the fade colour alpha is ui_fill_alpha.fill_alpha and the cleared word at 0x8012E6D0 is ui_palette_img (native/types.h). The colour record passed to ui_palette_set is the one at 0x8011EACC, which has no native home yet (only its alpha byte): its address stays a constant.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_ui_fade_apply(u16 arg0);

void pp_ui_fade_apply(u16 arg0)
{
    if (ui_fill_alpha.fill_alpha != arg0) {
        ui_fill_alpha.fill_alpha = (u8)arg0;
        ui_palette_img = NULL;
    }
    pp_ui_palette_fade_set();
    pp_ui_draw_flags_set(32);
}

PPRet pp_thunk_ui_fade_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_fade_apply((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_fade_apply = { "ui_fade_apply", 0x8008A38Cu, "i", 'v', 32, pp_thunk_ui_fade_apply, 'g' };
