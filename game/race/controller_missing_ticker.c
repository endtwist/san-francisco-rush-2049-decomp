/*
 * controller_missing_ticker — scrolls a message across the screen for the first player whose controller is not connected.
 *
 * Not a countdown. Each frame it scans the local players (one when game_mode is 2,
 * otherwise num_humans) for the first pad whose connected flag is 0 and stores that
 * index at 0x801613B0. If every pad is connected it parks the scroll position
 * (word 0x801146F8) at 320 and returns. Otherwise it builds a line from the
 * pointers at byte offsets 496, 500, 504, 508 and 512 of the lang_strs table, with
 * the player number (index + 1) and the player count, and draws it in font 11,
 * colour 22 at x = the scroll position. The line is at y = 8 when the game state has
 * bit 0x40000000, 4 or 8 set and at y = 205 otherwise, and is not drawn while game
 * state bit 1 or 2 is set. Each frame the position moves 1 pixel left; when the
 * line has scrolled fully off the left edge (text_width measures it) it wraps to 320.
 *
 * ROM: 0x800FBC30 (496 bytes)
 */
#include "pp_rt.h"

void pp_controller_missing_ticker(void);

void pp_controller_missing_ticker(void)
{
    PP_FRAME(_fp, 264);
    {
        s32 n;
        s32 i;
        u32 obj;
        u32 v;
        s32 x;
        s32 w;
        n = pp_ld_s32(0x8014A110u) == 2 ? 1 : (s32)pp_ld_s16(0x8014A108u);
        for (i = 0; i < n; i++)
            {
                if (pp_ld_s8(0x80156CF0u + (u32)(i * 16) * 1u) == 0)
                    {
                        break;
                    }
            }
        pp_st_s32(0x801613B0u, i);
        if (!(i < n))
            {
                pp_st_s32(0x801146F8u, 320);
                return;
            }
        (s32)pp_call_i(0x80004990u, "iii", "sprintf", 3, pp_ai(_fp + 0), pp_ai(0x80120308u), pp_ai((u32)(i + 1)));
        obj = pp_ld_u32(0x8017A4E4u);
        (s32)pp_call_i(0x80004990u, "iiiiiiiii", "sprintf", 9, pp_ai(_fp + 8), pp_ai(0x8012030Cu), pp_ai(pp_ld_u32(obj + 496 * 1u)), pp_ai(_fp + 0), pp_ai(pp_ld_u32(obj + 500 * 1u)), pp_ai(_fp + 0), pp_ai(pp_ld_u32(obj + 504 * 1u)), pp_ai((u32)n), pp_ai(pp_ld_u32(obj + 508 * 1u)));
        pp_call_v(0x800A4770u, "ii", "strcat", 2, pp_ai(_fp + 8), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 512 * 1u)));
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(22));
        v = pp_ld_u32(0x801174B4u);
        if (!(v & 1) && !(v & 2))
            {
                if ((v & 1073741824) || (v & 4) || (v & 8))
                    {
                        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)pp_ld_s32(0x801146F8u)), pp_ai(8), pp_ai(_fp + 8));
                    }
                else
                    {
                        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)pp_ld_s32(0x801146F8u)), pp_ai(205), pp_ai(_fp + 8));
                    }
            }
        x = pp_ld_s32(0x801146F8u);
        w = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(_fp + 8), pp_ai((u32)-1));
        pp_st_s32(0x801146F8u, x - 1);
        if (x - 1 < -w)
            {
                pp_st_s32(0x801146F8u, 320);
            }
    }
}

PPRet pp_thunk_controller_missing_ticker(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_missing_ticker();
    return r;
}
const PPPortInfo pp_info_controller_missing_ticker = { "controller_missing_ticker", 0x800FBC30u, "", 'v', 32, pp_thunk_controller_missing_ticker, 'g' };
