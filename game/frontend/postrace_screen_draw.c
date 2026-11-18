/*
 * postrace_screen_draw — draws the high-score and name-entry screens.
 *
 * Task handler (descriptor 0x801148C4; returns 1). Switches on the screen state 0x80140B20: 1 the unlocks message (unlocks_msg_draw); 2 the entered name (0x80143EF0, at most 22 characters) laid out centred in two rows one
 * glyph at a time; 3 for each player whose entry flag (0x80143F18[i]) is 1, highscore_name_entry_draw; 4 ghost_save_draw; 5 the top-5 table for track 0x801148D0 (rank with "%d", team colour from 0x80151AC0, name column,
 * time via text_ellipsize_to_width, score right-aligned at x 0x130).
 *
 * ROM: 0x80105480 (1780 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

#define LOCK()   (u32)rom_osRecvMesg(0x801461D0u, 0, 1)
#define UNLOCK() (u32)rom_osSendMesg(0x801461D0u, 0, 0)
#define SLOT(k)  (u32)text_font_set(k)
#define COLOR(c) text_color_set(c)
#define DRAW(x, y, s) text_draw((u32)(s32)(s16)(x), (u32)(s32)(s16)(y), s)
static u32 width(u32 s) { return text_width(s, -1); }
static u32 str(u32 off) { return pp_ld_u32(LD(g_lang_strs) + off); }
static void team_color(s32 row)
{
    s32 v = pp_ld_s8(0x80151AC0u + (u32)(LD(g_results.record_kind) * 5) + (u32)row);
    COLOR(v == -1 ? 1u : pp_ld_u32(0x801146ACu + (u32)v * 4u));
}

s32 pp_postrace_screen_draw(s32 arg0)
{
    PP_FRAME(fp, 0x248);
    (void)arg0;
    text_depth_set(0.0f);
    switch (pp_ld_u32(0x80140B20u)) {
    case 1:
        rom_unlocks_msg_draw();
        break;
    case 2: {
        LOCK(); SLOT(11); UNLOCK();
        COLOR(1);
        DRAW(0xA0 - (width(str(0x100)) >> 1), 0x50, str(0x100));
        DRAW(0xA0 - (width(str(0x104)) >> 1), 0x78, str(0x104));
        u32 nm = 0x80143EF0u;
        u32 len = text_char_count(nm);
        s32 n = len < 23 ? text_char_count(nm) : 22;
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
        s32 np = LD(g_num_humans);
        for (s32 i = 0; i < np; i++) {
            if (LD(new_aux, i, flag) == 1) {
                highscore_name_entry_draw(i);
                np = LD(g_num_humans);
            }
        }
        break;
    }
    case 4:
        rom_ghost_save_draw();
        break;
    case 5: {
        LOCK(); SLOT(13); UNLOCK();
        COLOR(1);
        u32 tt = LD(menu_assets.strings) + pp_ld_u16(LD(menu_assets.header) + 0x36) * 4u;
        u32 w = width(pp_ld_u32(tt + (u32)(LD(g_results.record_kind) * 4)));
        tt = LD(menu_assets.strings) + pp_ld_u16(LD(menu_assets.header) + 0x36) * 4u;
        DRAW(0xA0 - (w >> 1), 10, pp_ld_u32(tt + (u32)(LD(g_results.record_kind) * 4)));
        u32 buf = fp + 0x188;
        s32 y = 0x4C;
        for (s32 r = 0; r < 5; r++, y += 0x18) {
            rom_sprintf(buf, 0x80120674u, r + 1);
            LOCK(); SLOT(5); UNLOCK();
            team_color(r);
            u32 wr = width(buf);
            DRAW(0x10, y, buf);
            LOCK(); SLOT(11); UNLOCK();
            u32 col = LD(menu_assets.strings) + pp_ld_u16(LD(menu_assets.header) + 0x6E) * 4u + (u32)r * 4u;
            DRAW(wr + 0x10, y + 2, pp_ld_u32(col));
        }
        u32 tb = fp + 0x88;
        for (s32 r = 0; r < 5; r++) {
            LOCK(); SLOT(10); UNLOCK();
            team_color(r);
            text_ellipsize_to_width(tb, pp_ld_u32(0x80143FE0u + (u32)r * 4u), 0xA0);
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
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_postrace_screen_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_postrace_screen_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_postrace_screen_draw = { "postrace_screen_draw", 0x80105480u, "i", 'i', 32, pp_thunk_postrace_screen_draw, 'o' };
