/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_style_defaults
 *   ROM addr : 0x800B6748   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_defaults_a16/group.c (byte-matched; lock src/blob/groups/codex_defaults_a16/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_style_defaults.c (see docs/058). */
#include "pp_rt.h"

void pp_text_style_defaults(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant);

/* text_style_defaults @ 0x800B6748: mechanically ported by port.py */
void pp_text_style_defaults(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant)
{
    {
        pp_st_u8(rgba + 0 * 1u, pp_st_u8(rgba + 1 * 1u, pp_st_u8(rgba + 2 * 1u, 230)));
        pp_st_u8(rgba + 3 * 1u, 255);
        pp_st_f32(amount, -1.0f);
        pp_st_s16(x, 0);
        pp_st_s16(y, 0);
        pp_st_s8(bank, -1);
        pp_st_s8(mode, -1);
        pp_st_s8(variant, -1);
    }
}

PPRet pp_thunk_text_style_defaults(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_style_defaults(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_text_style_defaults = { "text_style_defaults", 0x800B6748u, "iiiiiii", 'v', 32, pp_thunk_text_style_defaults, 'g' };
