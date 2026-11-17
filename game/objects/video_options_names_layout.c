/*
 * video_options_names_layout — lays out the player-name box.
 *
 * Selects font 11 under the 0x801461D0 display lock, then for each of the four
 * slots with 0x8011AD40[i] == 1 counts the player and measures the widest name
 * and the widest label (a formatted string for slot 2). It stores into
 * 0x8011AD70: width (+4) = widest name + widest label + 10, height (+8) = line
 * height times the count, x (+0) = 160 - width / 2 and the label column x (+12)
 * = x + widest name + 5. Registers other than $a0 are clobbered, as in the ROM.
 *
 * ROM: 0x800B8650 (448 bytes)
 */
#include "pp_rt.h"

#define OBJ_MGR_UPDATE(p) ((u32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(p), pp_ai((u32)-1)))

void pp_video_options_names_layout(void)
{
    PP_FRAME(fp, 0x38);                   /* char buf[0x38] at ROM sp+0x48 */
    u32 buf = fp;
    u32 n = 0, wname = 0, wlabel = 0;
    s32 i;
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    for (i = 0; i < 4; i++) {
        u32 base = 0x8017A4E0u, v;
        if (pp_ld_s8(0x8011AD40u + (u32)i) != 1)
            continue;
        n++;
        u32 name = pp_ld_u32(pp_ld_u32(base + 0x10) + pp_ld_u16(pp_ld_u32(base + 0xC) + 0x52) * 4u + (u32)i * 4u);
        v = OBJ_MGR_UPDATE(name);
        if (wname < v) {
            name = pp_ld_u32(pp_ld_u32(base + 0x10) + pp_ld_u16(pp_ld_u32(base + 0xC) + 0x52) * 4u + (u32)i * 4u);
            wname = OBJ_MGR_UPDATE(name);
        }
        if (i == 2) {
            u32 e = pp_ld_u32(base + 0x10) + pp_ld_u16(pp_ld_u32(base + 0xC) + 0x54) * 4u;
            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x8012267Cu),
                      pp_ai(pp_ld_u32(e)), pp_ai(pp_ld_u32(e + 4)));
            v = OBJ_MGR_UPDATE(buf);
            if (wlabel < v) wlabel = OBJ_MGR_UPDATE(buf);
        } else {
            v = OBJ_MGR_UPDATE(0x80122684u);
            if (wlabel < v) wlabel = OBJ_MGR_UPDATE(0x80122688u);
        }
    }
    {
        u32 s0 = 0x8011AD70u;
        pp_st_u32(s0 + 4, wname + wlabel + 10);
        u32 v = (u32)(s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
        pp_st_u32(s0 + 8, v * n);
        s32 w = (s32)pp_ld_u32(s0 + 4);
        s32 x = 160 - w / 2;
        pp_st_u32(s0 + 0, (u32)x);
        pp_st_u32(s0 + 0xC, (u32)x + wname + 5);
    }
}

PPRet pp_thunk_video_options_names_layout(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_names_layout();
    return r;
}
const PPPortInfo pp_info_video_options_names_layout = { "video_options_names_layout", 0x800B8650u, "", 'v', 32, pp_thunk_video_options_names_layout, 'o' };
