/*
 * title_text_draw — draws a centred title line.
 *
 * Sets depth 0, draws the string (text table 0x8017A4E4, centred through camera_auto_follow) with the flag 0x801613E8 choosing the layout; the plain arm (flag not 1) also sets text colour 1.
 *
 * ROM: 0x80100B8C (408 bytes)
 */
#include "pp_rt.h"

s32 pp_title_text_draw(s32 arg0);

s32 pp_title_text_draw(s32 arg0)
{
    {
        s32 old;
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
        pp_st_s32(0x80118E20u, 1);
        pp_st_s32(0x80118E24u, 1);
        if (pp_ld_s8(0x801613E8u) == 1)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                old = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(13));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(22));
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai(160), pp_ai(10), pp_ai(320), pp_ai(110), pp_ai((u32)-1), pp_ai(0), pp_ai(0x8012029Cu));
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai(160), pp_ai(190), pp_ai(320), pp_ai(110), pp_ai((u32)-1), pp_ai(0), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 33 * 4u)));
            }
        else
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                old = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(22));
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai(160), pp_ai(185), pp_ai(320), pp_ai(110), pp_ai((u32)-1), pp_ai(0), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 32 * 4u)));
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));   /* 0x80100CDC: this arm only */
            }
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 0);
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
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
