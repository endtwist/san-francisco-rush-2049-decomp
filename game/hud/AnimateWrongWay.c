/*
 * AnimateWrongWay — per-frame task that shows the wrong-way warning.
 *
 * Unless game mode is 5, for each of the nplayers players it decides whether the player is going the wrong way (the car's angle outside the range
 * wrong_way.range_min..range_max while state bit 0x400000 is set, car not finished, hud_shifter_wrong_way.wrong_way_on nonzero, mode not 1). It
 * keeps a flag (wrong_way_active[i]) and start time (track_state_block.wrong_way_time[i]) and after 2 seconds draws the warning under the
 * ghost_port_status[4] lock. The race record is game_car[i]; the warning position is wrong_way_anchor[players - 1]. The warning text is a language
 * string of lang_text.strs.
 *
 * ROM: 0x80108AB0 (760 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_str.h"
#include "frontend/text_native.h"

s32 pp_AnimateWrongWay(s32 arg0);

/* the "wrong way" string: entry 26 of the language string table */
static const u8 *warning_text(void)
{
    return nat_str_entry(lang_text.strs, 0x68u);
}


s32 pp_AnimateWrongWay(s32 arg0)
{
    s32 n;
    s32 i;

    (void)arg0;
    if (game_mode == 5)
        return 1;
    pp_text_depth_set(0.0f);
    n = nplayers;
    justify = 1;
    justify_v = 1;
    for (i = 0; i < n; i++) {
        const CarData *car = &NAT_AT(game_car, i);
        f32 angle = car->angle;
        f32 d;
        int quiet;

        if (wrong_way.range_min <= angle && angle <= wrong_way.range_max)
            quiet = 1;
        else if ((s32)(gstate << 9) >= 0)
            quiet = 1;
        else if (car->place_locked == 1)
            quiet = 1;
        else if (hud_shifter_wrong_way.wrong_way_on == 0)
            quiet = 1;
        else
            quiet = game_mode == 1;
        if (quiet) {
            NAT_AT(wrong_way_active, i) = 0;
            NAT_AT(track_state_block.wrong_way_time, i) = timer_sec;
            continue;
        }
        d = timer_sec - track_state_block.wrong_way_time[i];
        wrong_way_active[i] = 1;
        if (d < 2.0f)
            continue;
        {
            const HudAnchorRow *anchor;
            s32 x;
            s32 y;

            pp_text_font_set_locked(n == 1 ? 10 : 11);
            screen_fade_set(text_pulse * 255.0f);
            anchor = &NAT_AT(wrong_way_anchor, nplayers - 1);
            x = anchor->x[nat_idx(i, 4)];
            y = anchor->y[i];
            pp_text_color_set(0);
            pp_text_draw((s16)(x + 1), (s16)(y + 1), warning_text());
            pp_text_color_set(14);
            pp_text_draw((s16)x, (s16)y, warning_text());
        }
        n = nplayers;
    }
    justify_v = 3;
    justify = 0;
    screen_fade_set(-1.0f);
    pp_text_depth_set(-1.0f);
    return 1;
}
