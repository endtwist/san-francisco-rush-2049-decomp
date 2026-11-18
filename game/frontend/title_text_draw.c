/*
 * title_text_draw — draws a centred title line.
 *
 * Sets depth 0, draws the string (text table 0x8017A4E4, centred through text_draw_wrapped) with the flag 0x801613E8 choosing the layout; the plain arm (flag not 1) also sets text colour 1.
 *
 * ROM: 0x80100B8C (408 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_title_text_draw(s32 arg0);

s32 pp_title_text_draw(s32 arg0)
{
    {
        s32 old;
        text_depth_set(0.0f);
        pp_st_s32(0x80118E20u, 1);
        pp_st_s32(0x80118E24u, 1);
        if (pp_ld_s8(0x801613E8u) == 1)
            {
                rom_osRecvMesg(0x801461D0u, 0, 1);
                old = text_font_set(13);
                rom_osSendMesg(0x801461D0u, 0, 0);
                text_color_set(22);
                text_draw_wrapped(160, 10, 320, 110, -1, 0, 0x8012029Cu);
                text_draw_wrapped(160, 190, 320, 110, -1, 0, pp_ld_u32(LD(g_lang_strs) + 33 * 4u));
            }
        else
            {
                rom_osRecvMesg(0x801461D0u, 0, 1);
                old = text_font_set(11);
                rom_osSendMesg(0x801461D0u, 0, 0);
                text_color_set(22);
                text_draw_wrapped(160, 185, 320, 110, -1, 0, pp_ld_u32(LD(g_lang_strs) + 32 * 4u));
                text_color_set(1);   /* 0x80100CDC: this arm only */
            }
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 0);
        text_depth_set(-1.0f);
        return 1;
    }
}

PPRet pp_thunk_title_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_title_text_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_title_text_draw = { "title_text_draw", 0x80100B8Cu, "i", 'i', 32, pp_thunk_title_text_draw, 'o' };
