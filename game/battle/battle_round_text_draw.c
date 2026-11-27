/*
 * battle_round_text_draw — battle-mode HUD task that draws the round or score line.
 *
 * The HUD task handler; the argument is the task record (a Blit). A pending hide flag is consumed first with UpdateBlit and, if it is still set, the
 * frame is skipped. Otherwise, under the text lock with font 13, it builds the line in a local buffer: "CONTROLLER n name" while a pad is missing, a
 * language string for the game states 7 and 8, nothing for state 6, and in the other states the name of the menu player followed by a language
 * string. It picks the text colour and draws the line centred on the pause panel's anchor, using the text width. Returns 1.
 *
 * ROM: 0x8010B5D0 (556 bytes)
 */
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "battle/src/battle_calls.h"

extern s32 pp_text_font_set(s32 selection);                /* frontend/text_font_set.c */

s32 pp_battle_round_text_draw(Blit *rec);

s32 pp_battle_round_text_draw(Blit *rec)
{
    u8 buf[0x38];
    s32 x, y;
    const u8 *str;
    u32 w;

    if (rec->hide != 0) {
        rec->hide = 0;
        pp_UpdateBlit(rec);
        if (rec->hide != 0)
            return 1;
    }
    memset(buf, 0, sizeof buf);
    pp_text_depth_set(0.0f);
    nat_text_lock_take();
    (void)pp_text_font_set(13);
    nat_text_lock_give();
    x = pause_panel.anchor_x;
    y = pause_panel.anchor_y;
    str = buf;
    if (pause_pad_present != 0) {
        const RdlArg args[] = { RDL_I((u32)menu_player + 1u), RDL_S(lang_table_string(lang_text.strs, 0x3A4)), RDL_END };

        pp_text_sprintf(buf, (const u8 *)"CONTROLLER %d %s", args);
        pp_text_color_set(1);
    } else {
        s32 st = walk_disable;

        if (st == 7 || st == 8) {
            u32 idx = nat_be16(lang_text.header, 0x70);

            str = lang_table_string(lang_text.strings, idx * 4u + (u32)st * 4u);
            pp_text_color_set(1);
        } else if (st == 6) {
            buf[0] = 0;
        } else {
            u32 t = (u32)menu_player;
            u32 idx = nat_be16(lang_text.header, 0x70);
            const RdlArg args[] = { RDL_S(battle_player_name((s32)t)), RDL_S(lang_table_string(lang_text.strings, idx * 4u)), RDL_END };

            pp_text_sprintf(buf, (const u8 *)"%s %s", args);
            pp_text_color_set(NAT_AT(player_text_colors, t));
        }
    }
    w = (u32)pp_text_width(str, -1);
    pp_text_draw((s16)((u32)x - (w >> 1)), (s16)y, str);
    pp_text_depth_set(-1.0f);
    return 1;
}
