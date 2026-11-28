/*
 * rdl_hud_race_clock -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The race clock is a hand port registered by the render adapter lane (render_adapters.c: hr_race_clock), which compiles rdl_hud.c into its own unit:
 * started from that table, the code under test was the adapter's copy (no trampolines on its callees) and no dc-pre statement ran. This entry is
 * hr_race_clock (the element address as the one argument) started from rdl_hud.c itself, after the text state of dc_text.h that its real callees
 * (text_font_set, font_char_width, text_draw) read: the font table count, the font tables, the texture banks and the glyph page textures.
 */
#include "../tools/native/harness/n64_ser.h"
#include "dc_text.h"

s32 rdl_hud_race_clock(Blit *blit);

static PPRet dc_thunk_rdl_hud_race_clock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    dc_text_prepare();
    r.i = (u32)rdl_hud_race_clock((Blit *)n64_map_host(a[0].v.i));
    return r;
}
const PPPortInfo dc_info_rdl_hud_race_clock = { "hud_race_clock", 0x8010761Cu, "i", 'i', 32, dc_thunk_rdl_hud_race_clock, 'h' };
