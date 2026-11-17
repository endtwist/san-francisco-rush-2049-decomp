/* wave-2 hand port (game/frontend).
 *   function : postrace_screen_draw   ROM addr : 0x80105480   size: 1780 bytes
 *   source   : hand-decompiled from the ROM disassembly (the registered-heads stand-in
 *              copy in cloud/work/registered-heads/seeds/unlocks_msg_draw/group.c differs on
 *              every real state: ~4.9 KB of display list and the return value).
 * High-score / name-entry screen task handler (descriptor 0x801148C4; arg = task
 * record, unused; returns 1). Switch on the screen state 0x80140B20 (jump table
 * 0x801248A0): 1 unlocks_msg_draw; 2 the entered name (0x80143EF0, <= 22 chars) laid out
 * centred two rows, one glyph at a time; 3 for each player whose entry flag
 * (0x80143F18[i]) is 1, highscore_name_entry_draw (IPA: player index in s5; its tail is what the
 * inventory calls highscore_entry_anim); 4 ghost_save_draw; 5 the top-5 table for track
 * 0x801148D0 (rank "%d" via sprintf, team colour from 0x80151AC0, name column, time
 * via race_position_update, right-aligned score at x 0x130). */
#include "pp_rt.h"

#define LOCK()   pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1))
#define UNLOCK() pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0))
#define SLOT(k)  pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(k))
#define COLOR(c) pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(c))
#define DRAW(x, y, s) pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)(x)), \
                                pp_ai((u32)(s32)(s16)(y)), pp_ai(s))
static u32 width(u32 s) { return pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(s), pp_ai((u32)-1)); }
static u32 str(u32 off) { return pp_ld_u32(pp_ld_u32(0x8017A4E4u) + off); }
static void team_color(s32 row)
{
    s32 v = pp_ld_s8(0x80151AC0u + (u32)(pp_ld_s8(0x801148D0u) * 5) + (u32)row);
    COLOR(v == -1 ? 1u : pp_ld_u32(0x801146ACu + (u32)v * 4u));
}

s32 pp_postrace_screen_draw(s32 arg0)
{
    PP_FRAME(fp, 0x248);
    (void)arg0;
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    switch (pp_ld_u32(0x80140B20u)) {
    case 1:
        pp_call_v(0x80103D28u, "", "unlocks_msg_draw", 0);
        break;
    case 2: {
        LOCK(); SLOT(11); UNLOCK();
        COLOR(1);
        DRAW(0xA0 - (width(str(0x100)) >> 1), 0x50, str(0x100));
        DRAW(0xA0 - (width(str(0x104)) >> 1), 0x78, str(0x104));
        u32 nm = 0x80143EF0u;
        u32 len = pp_call_i(0x800BE744u, "i", "text_char_count", 1, pp_ai(nm));
        s32 n = len < 23 ? (s32)pp_call_i(0x800BE744u, "i", "text_char_count", 1, pp_ai(nm)) : 22;
        s32 per = (n + 1) / 2;
        pp_st_u8(fp + 0x1F1, 0);
        s32 x0 = 0xA0 - per * 10 / 2;
        s32 x = x0, y = 0x5F;
        if (n > 0) {
            s32 k = 0;
            u32 p = nm;
            do {
                pp_st_u8(fp + 0x1F0, pp_ld_u8(p));
                u32 w = width(fp + 0x1F0);
                DRAW((u32)(x + 5) - (w >> 1), y, fp + 0x1F0);
                k++;
                x += 10;
                if (k % per == 0) { x = x0; y += 10; }
                p++;
            } while (k != n);
        }
        break;
    }
    case 3: {
        s32 np = pp_ld_s16(0x8014A108u);
        for (s32 i = 0; i < np; i++) {
            if (pp_ld_s8(0x80143F18u + (u32)i) == 1) {
                pp_call_v(0x80104704u, "i", "highscore_name_entry_draw", 1, pp_ai((u32)i));
                np = pp_ld_s16(0x8014A108u);
            }
        }
        break;
    }
    case 4:
        pp_call_v(0x80104B14u, "", "ghost_save_draw", 0);
        break;
    case 5: {
        LOCK(); SLOT(13); UNLOCK();
        COLOR(1);
        u32 tt = pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x36) * 4u;
        u32 w = width(pp_ld_u32(tt + (u32)(pp_ld_s8(0x801148D0u) * 4)));
        tt = pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x36) * 4u;
        DRAW(0xA0 - (w >> 1), 10, pp_ld_u32(tt + (u32)(pp_ld_s8(0x801148D0u) * 4)));
        u32 buf = fp + 0x188;
        s32 y = 0x4C;
        for (s32 r = 0; r < 5; r++, y += 0x18) {
            pp_call_i(0x80004990u, "iii", "sprintf", 3, pp_ai(buf), pp_ai(0x80120674u), pp_ai((u32)(r + 1)));
            LOCK(); SLOT(5); UNLOCK();
            team_color(r);
            u32 wr = width(buf);
            DRAW(0x10, y, buf);
            LOCK(); SLOT(11); UNLOCK();
            u32 col = pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x6E) * 4u + (u32)r * 4u;
            DRAW(wr + 0x10, y + 2, pp_ld_u32(col));
        }
        u32 tb = fp + 0x88;
        for (s32 r = 0; r < 5; r++) {
            LOCK(); SLOT(10); UNLOCK();
            team_color(r);
            pp_call_v(0x800BE7BCu, "iii", "race_position_update", 3, pp_ai(tb), pp_ai(pp_ld_u32(0x80143FE0u + (u32)r * 4u)),
                      pp_ai(0xA0));
            DRAW(0x45, 0x50 + r * 0x18, tb);
        }
        for (s32 r = 0; r < 5; r++) {
            u32 nm = 0x80143F20u + (u32)r * 10u;
            LOCK();
            pp_st_u32(fp + 0x7C, SLOT(2));
            UNLOCK();
            team_color(r);
            DRAW(0x130 - width(nm), 0x50 + r * 0x18, nm);
        }
        break;
    }
    default:
        break;
    }
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_postrace_screen_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_postrace_screen_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_postrace_screen_draw = { "postrace_screen_draw", 0x80105480u, "i", 'i', 32, pp_thunk_postrace_screen_draw, 'o' };
