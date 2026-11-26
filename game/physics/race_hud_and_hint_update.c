/*
 * race_hud_and_hint_update -- race HUD start-up and the rotating hint box.
 *
 * The first time through a race it clears the four HUD icon slots (three floats and two s16 model ids each) and starts the HUD sounds and loops
 * (variants for the pad configuration, debug_flags bit 3 and 2 or 3 players; modes 4 and 6 call the battle HUD setup instead of the standard cue).
 * With debug_flags bit 3 and the hint enable flag set, every hint interval it advances to the next hint text, picks a random screen corner (0..3)
 * from the seed generator, measures the title and lines (up to 11 pointers per hint) and opens a text box at that corner.
 *
 * The four players' icon slots are laptime_timer[i], split_time[i] and split_last[i] (the three floats) and hud_coin_icon[i * 2 + j].handle (the two
 * model ids). The blit lists are race_hud_blits and race_hud_debug_blit, handed to pp_NewMultiBlit as descriptor tables; the blit chains the HUD keeps
 * are race_hud.blit_main / blit_standard and players_hud_blit. The hint lines are hint_texts[hint].strs[line], the hint title an entry of the menu
 * strings (lang_text.strings with the header halfword 0).
 *
 * ROM: 0x800F0100
 */
#include "native/nat_str.h"
#include "native/nat_font.h"
#include "native/nat_buf.h"
#include "native/nat_lock_ids.h"

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
void bv_deadline_set(f32 secs);   /* boot/boot_vi.c: viScheduleTick */
void battle_hud_setup(void);   /* battle/src/battle_hud.c: the battle HUD setup */
s32 pp_text_font_set(s32 selection);
void pp_ui_boxes_release_all(s32 all);
UiBox *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 anim, s32 anim_id, s32 own);

f32 viGetTimeToDeadline(void);   /* boot/boot_vi.c: (deadline - tick) * seconds per tick */
s32 pp_text_width(const u8 *str, s16 maxlen);   /* frontend/text_width.c */

void pp_race_hud_and_hint_update(void);

/* the blit lists of the HUD, back to back in race_hud_blits: the standard list (89 entries), the main list (8), then one entry each for two and three players */
#define HUD_LIST_STANDARD 0
#define HUD_LIST_MAIN 89
#define HUD_LIST_TWO_PLAYERS 97
#define HUD_LIST_THREE_PLAYERS 98

/* the width of a hint line (a string of the data segment) */
static u32 width(const void *s)
{
    NatWin w;
    const u8 *str;
    u32 result;

    nat_font_attach();
    str = nat_win_open(&w, nat_map_n64(s), NAT_WIN);
    result = (u32)pp_text_width(str, -1);
    nat_win_close(&w);
    return result;
}
/* the width of the hint title (a string of the language resource: native bytes) */
static u32 title_width(const u8 *s)
{
    nat_font_attach();
    return (u32)pp_text_width(s, -1);
}
/* the blit group of `count` descriptors from `list` */
static Blit *blit_group(const BlitDescriptor *list, s32 count)
{
    return pp_NewMultiBlit(0, 0, list, (s16)count);
}
/* line `line` of hint `hint` (NULL past the last line) */
static const void *hint_line(s32 hint, s32 line)
{
    return NAT_AT(NAT_AT(hint_texts, hint).strs, line);
}

void pp_race_hud_and_hint_update(void)
{
    int init = 0;

    if (race_hud.blit_main == NULL) {
        s32 i, j;
        u32 fl;

        for (i = 0; i < 4; i++) {
            laptime_timer[i] = 0.0f;
            split_time[i] = 0.0f;
            split_last[i] = 0.0f;
            for (j = 0; j < 2; j++)
                hud_coin_icon[i * 2 + j].handle = -1;
        }
        fl = gstate;
        if ((s32)(fl << 6) < 0 || (fl & 8)) {
            race_hud.blit_main = blit_group(&race_hud_debug_blit, 1);
        } else {
            if (expansion_pak != 0 || track_index >= 6) {
                s32 n = nplayers;

                if (n == 2)
                    players_hud_blit = blit_group(&race_hud_blits[HUD_LIST_TWO_PLAYERS], 1);
                else if (n == 3)
                    players_hud_blit = blit_group(&race_hud_blits[HUD_LIST_THREE_PLAYERS], 1);
            }
            if (game_mode == 6 || game_mode == 4)
                battle_hud_setup();
            else
                race_hud.blit_standard = blit_group(&race_hud_blits[HUD_LIST_STANDARD], 0x59);
            race_hud.blit_main = blit_group(&race_hud_blits[HUD_LIST_MAIN], 8);
        }
        results_order_built = 0;
        init = 1;
    }
    if (!(gstate & 8))
        return;
    if (hints_enabled == 0)
        return;
    if (init) {
        f32 t;

        hint_index = -1;
        bv_deadline_set(90.0f);
        t = viGetTimeToDeadline();
        hint_period = t / 13.0f;
        hint_next_time = timer_sec;
    }
    {
        f32 next = hint_next_time;
        f32 per, r, m, q;
        u32 lcg;
        const u8 *title;
        s32 hint, corner, x, y;
        const void *line;

        if (!(next <= timer_sec))
            return;
        per = hint_period;
        lcg = (u32)seed.state * 0x41C64E6Du + 0x3039u;
        hint_index = hint_index + 1;
        seed.state = (s32)lcg;
        hint_next_time = next + per;
        r = (f32)(((s32)lcg >> 16) & 0x7FFF);
        m = r * 4.0f;
        q = m / 32768.0f;
        hint_corner = pp_f2i_s32(q);
        nat_lock_take(NAT_LOCK_FONT);
        (void)pp_text_font_set(11);
        nat_lock_give(NAT_LOCK_FONT);
        hint = hint_index;
        title = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0) * 4u + (u32)hint * 4u);
        hint_width = title_width(title);
        hint_line_count = 0;
        line = hint_line(hint, 0);
        while (line != NULL) {
            if (hint_width < width(line))
                hint_width = width(hint_line(hint, (s32)hint_line_count));
            hint_line_count = hint_line_count + 1;
            line = hint_line(hint, (s32)hint_line_count);
        }
        corner = hint_corner;
        if (corner == 0) {
            x = 0x14;
            y = 0x14;
        } else if (corner == 1) {
            x = 0x118 - (s32)hint_width;
            y = 0x14;
        } else if (corner == 2) {
            x = 0x14;
            y = 0x91 - (s32)hint_line_count * 10;
        } else {
            x = 0x118 - (s32)hint_width;
            y = 0x91 - (s32)hint_line_count * 10;
        }
        pp_ui_boxes_release_all(0);
        (void)pp_ui_box_create(x, y, (s32)((u32)x + hint_width + 0x14), (s32)(hint_line_count * 10u + (u32)y + 0x20), 0xC0, 0, 0, 0);
    }
}
