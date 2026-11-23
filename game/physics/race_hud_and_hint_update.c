/*
 * race_hud_and_hint_update — race HUD start-up and the rotating hint box.
 *
 * The first time through a race (0x80154198 == 0) it clears the four HUD icon
 * slots (three floats and two s16 model ids each) and starts the HUD sounds
 * and loops (variants for the pad configuration, debug_flags bit 3 and 2 or 3
 * players; modes 4 and 6 call the overlay 0x803925D0 instead of cue
 * 0x80114C58). With debug_flags bit 3 and 0x80138660 set, every 0x8015462C
 * seconds it advances to the next hint text, picks a random screen corner
 * (0..3) from the LCG at 0x8011735C, measures the title and lines (up to 11
 * pointers per hint) and opens a text box at that corner. Despite the name
 * it draws no skid marks.
 *
 * ROM: 0x800F0100 (1396 bytes)
 * dc-direct: 0x800B4200=frontend/text_font_set.c, 0x800B45BC=audio/ui_boxes_release_all.c, 0x800B3B4C=frontend/ui_box_create.c
 * Native: the four players' icon slots are laptime_timer[i], split_time[i] and split_last[i] (the three floats) and hud_coin_icon[i * 2 + j].handle (the two
 * model ids); text_font_set, ui_boxes_release_all and ui_box_create are the native functions, called directly (the scalar callees). The blit lists are the roots
 * race_hud_blits (the standard list from entry 0, the main list from entry 89, the two- and three-player entries 97 and 98) and race_hud_debug_blit, handed to
 * pp_NewMultiBlit as descriptor tables; the blit handles the HUD keeps are the model's address words (race_hud) or the typed players_hud_blit. bv_deadline_set (the
 * tick start) and the battle HUD setup b_803925D0_hud_setup are called directly; the time to the deadline is pp_shim_viGetTimeToDeadline. The hint lines are
 * arr_80114A0C[hint].strs[line] (string pointers of the data segment, measured through a byte window), the hint title an entry of the menu
 * strings (lang_text.strings with the header halfword 0, nat_be16 / nat_be32).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_font.h"
#include "native/nat_buf.h"
#include "native/nat_lock_ids.h"

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
void bv_deadline_set(f32 secs);   /* boot/boot_vi.c: viScheduleTick */
void b_803925D0_hud_setup(void);   /* battle/src/battle_hud.c: the battle HUD setup, 0x803925D0 */
s32 pp_text_font_set(s32 selection);
void pp_ui_boxes_release_all(s32 all);
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);

f32 pp_shim_viGetTimeToDeadline(void);   /* runtime/shims/shims.c */
s32 pp_text_width(const u8 *str, s16 maxlen);   /* frontend/text_width.c */

void pp_race_hud_and_hint_update(void);

/* the blit lists of the HUD, back to back in race_hud_blits: the standard list (89 entries), the main list (8), then one entry each for two and three players */
#define HUD_LIST_STANDARD 0
#define HUD_LIST_MAIN 89
#define HUD_LIST_TWO_PLAYERS 97
#define HUD_LIST_THREE_PLAYERS 98

/* the width of a hint line (a ROM string of the data segment: the bytes are read through a window) */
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
    return NAT_AT(NAT_AT(arr_80114A0C, hint).strs, line);
}

void pp_race_hud_and_hint_update(void)
{
    int init = 0;

    if (race_hud.blit_main == 0) {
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
            race_hud.blit_main = nat_map_n64(blit_group(&race_hud_debug_blit, 1));
        } else {
            if (unk_80156994 != 0 || track_index >= 6) {
                s32 n = nplayers;

                if (n == 2)
                    players_hud_blit = blit_group(&race_hud_blits[HUD_LIST_TWO_PLAYERS], 1);
                else if (n == 3)
                    players_hud_blit = blit_group(&race_hud_blits[HUD_LIST_THREE_PLAYERS], 1);
            }
            if (game_mode == 6 || game_mode == 4)
                b_803925D0_hud_setup();
            else
                race_hud.blit_standard = nat_map_n64(blit_group(&race_hud_blits[HUD_LIST_STANDARD], 0x59));
            race_hud.blit_main = nat_map_n64(blit_group(&race_hud_blits[HUD_LIST_MAIN], 8));
        }
        unk_80142D70 = 0;
        init = 1;
    }
    if (!(gstate & 8))
        return;
    if (unk_80138660 == 0)
        return;
    if (init) {
        f32 t;

        unk_80154394 = -1;
        bv_deadline_set(90.0f);
        t = pp_shim_viGetTimeToDeadline();
        unk_8015462C = t / 13.0f;
        unk_80154644 = timer_sec;
    }
    {
        f32 next = unk_80154644;
        f32 per, r, m, q;
        u32 lcg;
        const u8 *title;
        s32 hint, corner, x, y;
        const void *line;

        if (!(next <= timer_sec))
            return;
        per = unk_8015462C;
        lcg = (u32)seed.unk_0_0 * 0x41C64E6Du + 0x3039u;
        unk_80154394 = unk_80154394 + 1;
        seed.unk_0_0 = (s32)lcg;
        unk_80154644 = next + per;
        r = (f32)(((s32)lcg >> 16) & 0x7FFF);
        m = r * 4.0f;
        q = m / 32768.0f;
        unk_801543A0 = pp_f2i_s32(q);
        nat_lock_take(NAT_LOCK_FONT);
        (void)pp_text_font_set(11);
        nat_lock_give(NAT_LOCK_FONT);
        hint = unk_80154394;
        title = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0) * 4u + (u32)hint * 4u);
        unk_801543A8 = title_width(title);
        unk_801543B0 = 0;
        line = hint_line(hint, 0);
        while (line != NULL) {
            if (unk_801543A8 < width(line))
                unk_801543A8 = width(hint_line(hint, (s32)unk_801543B0));
            unk_801543B0 = unk_801543B0 + 1;
            line = hint_line(hint, (s32)unk_801543B0);
        }
        corner = unk_801543A0;
        if (corner == 0) {
            x = 0x14;
            y = 0x14;
        } else if (corner == 1) {
            x = 0x118 - (s32)unk_801543A8;
            y = 0x14;
        } else if (corner == 2) {
            x = 0x14;
            y = 0x91 - (s32)unk_801543B0 * 10;
        } else {
            x = 0x118 - (s32)unk_801543A8;
            y = 0x91 - (s32)unk_801543B0 * 10;
        }
        pp_ui_boxes_release_all(0);
        (void)pp_ui_box_create(x, y, (s32)((u32)x + unk_801543A8 + 0x14), (s32)(unk_801543B0 * 10u + (u32)y + 0x20), 0xC0, 0, 0, 0);
    }
}

PPRet pp_thunk_race_hud_and_hint_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_hud_and_hint_update();
    return r;
}
const PPPortInfo pp_info_race_hud_and_hint_update = { "race_hud_and_hint_update", 0x800F0100u, "", 'v', 32, pp_thunk_race_hud_and_hint_update, 'o' };
