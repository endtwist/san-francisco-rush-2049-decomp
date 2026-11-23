/*
 * hud_place_counter_draw — draws the "place/total" position counter for each car.
 * Despite its name it is a position display for the whole race, not a finish handler. For each tracked car
 * (race_car_tracked) whose place is not locked it draws three characters: the car's
 * place as a digit (place + '1'), a "/" and the entrant count (the s16 at 0x801543CA,
 * plus '0'), for example "2/4". The first digit is drawn in the car's colour (table
 * at 0x80116168, 4 bytes per car) and the others in colour 1, each twice: first a
 * shadow at +1,+1 in colour 0. The font is 8 for one car and 5 for more (the last
 * character 5 or 6). Positions come from the layout table at 0x80115CA8. It always
 * returns 1, and draws nothing in attract mode (game state bit 8), with fewer than
 * two entrants, in game mode 1, or while the byte at 0x8016137C is 0.
 *
 * Native: the string is a local buffer (the original's frame is 8 bytes: the one-character string at +0, the three characters at +4);
 * the layout table is place_layout (spec: 32 words), the entrant count track_state_block.nslots, the places game_car[p].place /
 * place_locked_EF, the colour table place_counter_color[p]. text_draw is the native callee (a direct call in the end state; under the harness
 * its registry call is replayed with the character staged into the frame words); the other callees keep their registry calls.
 * The stale frame bytes (+2, +3, +7) are never read.
 *
 * ROM: 0x80107AF4 (1000 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef hud_place_counter_draw   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_lock_ids.h"
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
s32 pp_font_char_width(u16 id);
s32 race_car_tracked(s32 slot);
void pp_text_color_set(s32 mode);
void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);

s32 hud_place_counter_draw(void);
void pp_text_draw(s16 x, s16 y, const u8 *object);

static void font(s32 n)
{
    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(n);
    nat_lock_give(NAT_LOCK_FONT);
}

/* hud_place_counter_draw @ 0x80107AF4 */
s32 hud_place_counter_draw(void)
{
    s32 step;
    s32 p;
    s32 s6;
    s32 y0;
    s32 y1;
    s32 c;
    u8 text[3];     /* the frame's +4 .. +6 */
    u8 ch[2];       /* +0, +1 */

    if ((gstate & 8) || track_state_block.nslots < 2 || game_mode == 1 || hud_options.show_lap_place_counters == 0)
        return 1;
    pp_text_depth_set(0.0f);
    justify_v = 3;
    justify = 1;
    font(nplayers == 1 ? 8 : 5);
    step = pp_font_char_width(56);
    text[1] = 47;
    text[2] = (u8)(track_state_block.nslots + 48);
    for (p = 0; p < nplayers; p++) {
        const CarData *car = &game_car[NAT_IDX(p, 6)];
        s32 col = NAT_IDX(p, 7);

        if (race_car_tracked((s16)p) == 0)
            continue;
        if (car->place_locked == 1)
            continue;
        y0 = place_layout.w[NAT_IDX(nplayers * 8 + p * 2 - 8 + 1, 32)];
        s6 = place_layout.w[NAT_IDX(nplayers * 8 + p * 2 - 8, 32)] - step;
        text[0] = (u8)(car->place + 49);
        y1 = (s16)(y0 + 1);
        y0 = (s16)y0;
        for (c = 0; c != 3; c++) {
            ch[0] = text[c];
            ch[1] = 0;
            if (c < 2)
                font(nplayers == 1 ? 8 : 5);
            else
                font(nplayers == 1 ? 5 : 6);
            pp_text_color_set(0);
            pp_text_draw((s16)(s6 + 1), (s16)y1, ch);
            if (c == 0)
                pp_set_text_rgba(place_counter_color[col].r, place_counter_color[col].g, place_counter_color[col].b, 255);
            else
                pp_text_color_set(1);
            pp_text_draw((s16)s6, (s16)y0, ch);
            s6 = s6 + step;
        }
    }
    justify_v = 3;
    justify = 0;
    pp_text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_hud_place_counter_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)hud_place_counter_draw();
    return r;
}
const PPPortInfo pp_info_hud_place_counter_draw = { "hud_place_counter_draw", 0x80107AF4u, "", 'i', 32, pp_thunk_hud_place_counter_draw, 'g' };
