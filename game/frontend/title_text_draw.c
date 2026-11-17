/* wave-2 hand fix (game/frontend) of the generated port.
 *   function : title_text_draw   ROM addr : 0x80100B8C   size: 408 bytes
 *   started from: gen/title_text_draw.c (port.py transform of cloud/work/s20261004/E/oc2.c)
 *   what was wrong: the source called dispatch_handler(1) after the if/else, i.e. on both arms. In the ROM only
 *     the flag != 1 arm calls it (0x80100CDC `jal 0x800B74A0; addiu a0, zero, 1`); the flag == 1 arm ends with
 *     `b 0x80100CE4` (0x80100C74), past that call. Evidence (cleanup lane C2, docs/123): designed lines with
 *     0x801613E8 = 1 and slot_state_setup stubbed (its resource load needs a cartridge DMA the oracle cannot
 *     serve) FAIL by 8 bytes at 0x8012E6D0 before the fix, PASS after. */
#include "pp_rt.h"

s32 pp_title_text_draw(s32 arg0);

/* title_text_draw @ 0x80100B8C: mechanically ported by port.py */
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
