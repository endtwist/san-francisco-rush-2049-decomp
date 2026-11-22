/*
 * postrace_screen_draw — draws the high-score and name-entry screens.
 *
 * Task handler (descriptor 0x801148C4; returns 1). Switches on the screen state 0x80140B20: 1 the unlocks message (unlocks_msg_draw); 2 the entered name (0x80143EF0, at most 22 characters) laid out centred in two rows one
 * glyph at a time; 3 for each player whose entry flag (0x80143F18[i]) is 1, highscore_name_entry_draw; 4 ghost_save_draw; 5 the top-5 table for track 0x801148D0 (rank with "%d", team colour from 0x80151AC0, name column,
 * time via text_ellipsize_to_width, score right-aligned at x 0x130).
 *
 * ROM: 0x80105480 (1780 bytes)
 * Native: the screen state is cur_80140B20, the entered name entry_name, the entry flags new_aux[i].flag, the record kind results.record_kind, the team slots places[kind].slot[row],
 * the colours arr_801146AC, the table names arr_80143FE0 (string addresses) and standings_text[r].text; the strings are entries of the language table (native/nat_str.h) and
 * of the menu-asset table (lang_text.strings with the header halfwords +0x36 and +0x6E); the rank format is the static string at 0x80120674. The three frame buffers
 * (one glyph with its terminator, the rank text, the ellipsized name) are local arrays at their frame addresses for the callees that take N64 addresses.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_unlocks_msg_draw(void);
void pp_ghost_save_draw(void);
void pp_text_depth_set(f32 value);
void pp_text_color_set(s32 mode);
s32 pp_text_font_set(s32 selection);

#undef postrace_screen_draw /* rom_calls.h: the registry call macro of this function */

s32 pp_postrace_screen_draw(s32 arg0);

#define LOCK()   (void)rom_osRecvMesg(0x801461D0u, 0, 1)
#define UNLOCK() (void)rom_osSendMesg(0x801461D0u, 0, 0)
#define SLOT(k)  (void)pp_text_font_set(k)
#define COLOR(c) pp_text_color_set(c)
#define DRAW(x, y, s) text_draw((u32)(s32)(s16)(x), (u32)(s32)(s16)(y), s)
#define FRAME 0x248u

static u32 width(u32 s) { return (u32)text_width(s, -1); }

/* the team colour of a row of the table of the current record kind (1 when the slot is empty) */
static void team_color(s32 row)
{
    s32 v = NAT_AT(places, results.record_kind).slot[nat_index(row, 5, __LINE__)];

    COLOR(v == -1 ? 1u : NAT_AT(arr_801146AC, v));
}

s32 pp_postrace_screen_draw(s32 arg0)
{
    u8 glyph[2];
    u8 rank[104];
    u8 name[256];
    u32 glyph_a, rank_a, name_a;

    (void)arg0;
    glyph_a = nat_frame_local(glyph, sizeof glyph, FRAME, 0x1F0);
    rank_a = nat_frame_local(rank, sizeof rank, FRAME, 0x188);
    name_a = nat_frame_local(name, sizeof name, FRAME, 0x88);
    pp_text_depth_set(0.0f);
    switch ((u32)cur_80140B20) {
    case 1:
        pp_unlocks_msg_draw();
        break;
    case 2: {
        u32 nm = nat_map_n64(entry_name);
        u32 len;
        s32 n, per, x0, x, y;

        LOCK(); SLOT(11); UNLOCK();
        COLOR(1);
        DRAW(0xA0 - (width(nat_map_n64(nat_str_entry(lang_text.strs, 0x100))) >> 1), 0x50, nat_map_n64(nat_str_entry(lang_text.strs, 0x100)));
        DRAW(0xA0 - (width(nat_map_n64(nat_str_entry(lang_text.strs, 0x104))) >> 1), 0x78, nat_map_n64(nat_str_entry(lang_text.strs, 0x104)));
        len = (u32)text_char_count(nm);
        n = len < 23 ? text_char_count(nm) : 22;
        per = (n + 1) / 2;
        glyph[1] = 0;
        x0 = 0xA0 - per * 10 / 2;
        x = x0;
        y = 0x5F;
        if (n > 0) {
            s32 k = 0;
            s32 p = 0;

            do {
                u32 w;

                glyph[0] = entry_name[nat_index(p, sizeof entry_name, __LINE__)];
                w = width(glyph_a);
                DRAW((u32)(x + 5) - (w >> 1), y, glyph_a);
                k++;
                x += 10;
                if (k % per == 0) { x = x0; y += 10; }
                p++;
            } while (k != n);
        }
        break;
    }
    case 3: {
        s32 np = num_humans;
        s32 i;

        for (i = 0; i < np; i++) {
            if (NAT_AT(new_aux, i).flag == 1) {
                highscore_name_entry_draw(i);
                np = num_humans;
            }
        }
        break;
    }
    case 4:
        pp_ghost_save_draw();
        break;
    case 5: {
        u32 w;
        s32 y = 0x4C;
        s32 r;
        const u8 *title;

        LOCK(); SLOT(13); UNLOCK();
        COLOR(1);
        title = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x36) * 4u + (u32)(results.record_kind * 4));
        w = width(nat_map_n64(title));
        DRAW(0xA0 - (w >> 1), 10, nat_map_n64(title));
        for (r = 0; r < 5; r++, y += 0x18) {
            u32 wr;

            rom_sprintf(rank_a, nat_map_n64(&arr_801202F8[(0x80120674u - 0x801202F8u) / 4u]), r + 1);
            LOCK(); SLOT(5); UNLOCK();
            team_color(r);
            wr = width(rank_a);
            DRAW(0x10, y, rank_a);
            LOCK(); SLOT(11); UNLOCK();
            DRAW(wr + 0x10, y + 2, nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x6E) * 4u + (u32)r * 4u)));
        }
        for (r = 0; r < 5; r++) {
            LOCK(); SLOT(10); UNLOCK();
            team_color(r);
            text_ellipsize_to_width(name_a, NAT_AT(arr_80143FE0, r), 0xA0);
            DRAW(0x45, 0x50 + r * 0x18, name_a);
        }
        for (r = 0; r < 5; r++) {
            u32 nm = nat_map_n64(NAT_AT(standings_text, r).text);

            LOCK();
            SLOT(2);
            UNLOCK();
            team_color(r);
            DRAW(0x130 - width(nm), 0x50 + r * 0x18, nm);
        }
        break;
    }
    default:
        break;
    }
    pp_text_depth_set(-1.0f);
    nat_local_release(name);
    nat_local_release(rank);
    nat_local_release(glyph);
    return 1;
}

PPRet pp_thunk_postrace_screen_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_postrace_screen_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_postrace_screen_draw = { "postrace_screen_draw", 0x80105480u, "i", 'i', 32, pp_thunk_postrace_screen_draw, 'o' };
