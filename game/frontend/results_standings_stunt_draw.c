/*
 * results_standings_stunt_draw — draws the stunt-mode results table.
 *
 * One row per player plus a header row, three columns: the player's name, their best stunt score and their total. Cells are boxed in the player's colour (blue, red, yellow, green) and the numbers printed with "%d".
 * Each print holds the ROM: 0x801461D0 display lock. Dispatched for game mode 4 by results_menu_draw.
 *
 * ROM: 0x80101D84 (1176 bytes)
 * Native: the player slot of each row is slots_80143F54_s1[row - 1].player, the scores are stunt_scores[slot].key / .best (the words at ROM: 0x8015204C and 0x80152040), the name is the string inside the note
 * object the player's handle names (ProfileRef.slot->name, as results_standings_text); the colour of a cell box (4 bytes), the name buffer (204 bytes) and the number buffer (40 bytes)
 * are locals. The string stunt_drone_name and the formats fmt_stunt_score / fmt_stunt_best are ROM strings of the model; the header texts are entries of the language table.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "render/rdl_text.h"

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);

void pp_results_standings_stunt_draw(void);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
void pp_results_cell_box_draw(s32 x, s32 width, const u8 *color, s32 y, s32 height);   /* frontend/results_cell_box_draw.c */
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);                  /* race/text_ellipsize_to_width.c */
void pp_text_draw(s16 x, s16 y, const u8 *object);                                     /* frontend/text_draw.c */

static void slot_locked(s32 sel)
{
    nat_text_lock_take();
    pp_text_font_set(sel);
    nat_text_lock_give();
}

void pp_results_standings_stunt_draw(void)
{
    u8 col[4];
    u8 name[0xCC];
    u8 num[0x28];
    s32 nrows = num_cars + 1, ncols = 3, r, c;
    const u8 *text = NULL;

    memset(col, 0, sizeof col);
    memset(name, 0, sizeof name);
    memset(num, 0, sizeof num);
    for (r = 0; r < nrows; r++)
        for (c = 0; c < ncols; c++) {
            if (r == 0 && c == 0)
                continue;
            col[0] = 0;
            col[1] = 0;
            col[2] = 0;
            col[3] = 0xC0;
            if (c > 0 && r > 0) {
                switch (NAT_AT(slots_80143F54_s1, r - 1).player) {
                case 0: col[2] = 0x80; break;
                case 1: col[0] = 0x80; break;
                case 2: col[1] = 0x80; col[0] = 0x80; break;
                case 3: col[1] = 0x80; break;
                default: break;
                }
            }
            pp_results_cell_box_draw(c * 60 + 70, 60, col, r * 14 + 36, 14);
        }
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    slot_locked(11);
    for (r = 0; r < nrows; r++) {
        for (c = 0; c < ncols; c++) {
            if (r == 0 && c == 0)
                continue;
            if (c == 0) {
                s32 y = (s16)(r * 14 + 43), x = (s16)(c * 60 + 100);
                s32 slot;

                slot_locked(11);
                slot = NAT_AT(slots_80143F54_s1, r - 1).player;
                if (slot < num_humans) {
                    const default_car_t *handle;

                    pp_text_color_set(NAT_AT(arr_801146AC, slot));
                    slot = NAT_AT(slots_80143F54_s1, r - 1).player;
                    handle = NAT_AT(players, slot).handle_48;
                    text = ((const ProfileRef *)handle)->slot->name;
                } else {
                    text = stunt_drone_name;
                    pp_text_color_set(4);
                }
                pp_text_ellipsize_to_width(name, text, 60);
                pp_text_draw((s16)x, (s16)y, name);
                slot_locked(11);
                continue;
            }
            if (r == 0) {
                slot_locked(12);
                if (c == 1) {
                    pp_text_color_set(1);
                    text = nat_str_entry(lang_text.strs, 0x208);
                } else if (c == 2) {
                    pp_text_color_set(1);
                    text = nat_str_entry(lang_text.strs, 0x354);
                }
            } else if (c == 1) {
                pp_text_color_set(1);
                text = num;
                {
                    const RdlArg args[] = { { 'i', { .i = (s32)NAT_AT(stunt_scores, NAT_AT(slots_80143F54_s1, r - 1).player).key } }, { 0, { 0 } } };

                    pp_text_sprintf(num, fmt_stunt_score, args);
                }
            } else if (c == 2) {
                pp_text_color_set(1);
                text = num;
                {
                    const RdlArg args[] = { { 'i', { .i = (s32)NAT_AT(stunt_scores, NAT_AT(slots_80143F54_s1, r - 1).player).best } }, { 0, { 0 } } };

                    pp_text_sprintf(num, fmt_stunt_best, args);
                }
            }
            if (c != 0)
                pp_text_draw((s16)(c * 60 + 100), (s16)(r * 14 + 43), text);
            slot_locked(11);
        }
    }
    pp_text_depth_set(-1.0f);
    justify_v = 3;
    justify = 0;
}

PPRet pp_thunk_results_standings_stunt_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_standings_stunt_draw();
    return r;
}
const PPPortInfo pp_info_results_standings_stunt_draw = { "results_standings_stunt_draw", 0x80101D84u, "", 'v', 32, pp_thunk_results_standings_stunt_draw, 'o' };
