/*
 * hud_finish_panel_anim — finish-screen HUD task.
 *
 * Counts the finished players (byte +0xEF of the 952-byte race records) and whether the local team (0x80152734) is present. When two or
 * more players have all finished it draws the centre banner box (cached in 0x80154360). Then, for each finished player, it draws a result panel at
 * the player's anchor (0x80115F28), with text chosen by game mode 0x8014A110: mode 4 a score line, 5 a time (m:ss.mmm) or a fixed string, 6 a count,
 * otherwise the position with the best lap and the time or team line. Text is formatted with sprintf into stack buffers. Returns 1.
 *
 * ROM: 0x80105EA8 (2508 bytes)
 * Native: the player records are cars[i] (laps_7E8, slot_7C6, kind), the race records game_car[i], the panel anchors wrong_way_anchor[players - 1].x[i] / .y[i] (the same 32-byte rows), the box handles
 * rumble_box[i] (rumble_box[4] is the cached banner box), the player's race record index is the first byte of players[i].car, the name the string inside the note object the player's handle names,
 * the strings the language string tables' entries (native/nat_str.h). The three text buffers (140, 32 and 32 bytes) are locals at their frame addresses (nat_frame_local), staged for the callee that reads
 * them; the format strings are entries of the pool hud_text and the language strings entries of the language string table, handed to the text sprintf callee as typed arguments. The unsigned float conversion
 * is kept as in the original (w2_f2u).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#include "render/rdl_text.h"
#include "frontend/text_native.h"
#include "native/nat_bits.h"
void pp_text_color_set(s32 mode);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

s32 pp_hud_finish_panel_anim(s32 arg0);

#define FRAME 0x190u

/* IDO float -> unsigned under round-to-zero (as emitted here): a valid cvt.w.s that
 * is negative gives 0xFFFFFFFF; an invalid one (>= 2^31 / NaN) retries biased by 2^31
 * and ORs the top bit (0xFFFFFFFF if still invalid). Hardware semantics; mipsi raises
 * no Invalid flag (gives 0x7FFFFFFF) - the two agree on every finite value < 2^31. */
static u32 w2_f2u(f32 f)
{
    if (!(f > -2147483649.0f && f < 2147483648.0f)) {
        f32 g = f - 2147483648.0f;
        if (!(g > -2147483649.0f && g < 2147483648.0f))
            return 0xFFFFFFFFu;
        return (u32)(s32)g | 0x80000000u;
    }
    s32 r = (s32)f;
    return r < 0 ? 0xFFFFFFFFu : (u32)r;
}

/* the offsets of the format strings in the pool hud_text */
#define TEXT_FMT_STUNT_SCORE 0x20       /* name, score, "points" */
#define TEXT_FMT_TRIAL_NAME 0x2C
#define TEXT_FMT_TRIAL_TIME 0x34        /* name, "time", minutes, seconds, milliseconds */
#define TEXT_FMT_BATTLE_COUNT 0x48
#define TEXT_FMT_BEST_TIME 0x54         /* "time", minutes, seconds, milliseconds */
#define TEXT_FMT_PANEL 0x64             /* name, position text, time text */

#define ARG_INT(v) { 'i', { .i = (s32)(v) } }
#define ARG_STR(s) { 'p', { .p = (s) } }
#define ARG_END { 0, { .i = 0 } }

/* the string the entry at byte offset off of the language string table names */
static const u8 *strtab(u32 off) { return nat_str_entry(lang_text.strs, off); }

/* the name inside the note object a player's handle names */
static const u8 *player_name(s32 player)
{
    return NAT_AT(players, player).handle_48->object->name;
}

/* the m:ss.mmm arguments of a finish time */
static void time_parts(f32 t, u32 *min, u32 *sec, u32 *ms)
{
    u32 whole = w2_f2u(t);

    *min = whole / 60u % 100u;
    *sec = whole % 60u;
    *ms = w2_f2u(t * 1000.0f) % 1000u;
}

s32 pp_hud_finish_panel_anim(s32 arg0)
{
    u8 line[0x8C];      /* the text of a panel (frame +0x104) */
    u8 pos_text[0x20];  /* the position and ordinal (frame +0xC8) */
    u8 time_text[0x20]; /* the best lap or time (frame +0xA8) */
    u32 line_addr, pos_addr, time_addr;
    s32 n;
    s32 i;
    s32 finished = 0;
    s32 team = 0;

    (void)arg0;
    memset(line, 0, sizeof line);
    memset(pos_text, 0, sizeof pos_text);
    memset(time_text, 0, sizeof time_text);
    line_addr = nat_frame_local(line, sizeof line, FRAME, 0x104);
    pos_addr = nat_frame_local(pos_text, sizeof pos_text, FRAME, 0xC8);
    time_addr = nat_frame_local(time_text, sizeof time_text, FRAME, 0xA8);

    n = nplayers;
    for (i = 0; i < n; i++) {
        if (total_laps == NAT_AT(cars, i).laps_7E8)
            team = 1;
        if (NAT_AT(game_car, NAT_AT(cars, i).slot_7C6).place_locked_EF == 1)
            finished++;
    }
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    nat_text_lock_take();
    pp_text_font_set(10);
    nat_text_lock_give();

    n = nplayers;
    if (n >= 2 && finished == n && (elimination_rule == 0 || team != 0)) {
        s32 me;

        if (rumble_box[4] == 0) {
            s32 half = pp_text_line_height() / 2;

            rumble_box[4] = ui_box_create(0x5B, 0x6A - half, 0xE5, half + 0x72, 0xC0, 0, 0, 1);
        }
        pp_text_color_set(0x16);
        me = slots_80143F54_s1[0].player;
        if (NAT_AT(cars, NAT_AT(cars, me).slot_7C6).kind == 1) {
            const RdlArg args[] = { ARG_END };

            pp_text_sprintf(line, strtab(0x320), args);
        } else if (unk_80150B60 != 0) {
            const RdlArg args[] = { ARG_INT((u32)unk_80150B60 + 1u), ARG_STR(&cars[0]), ARG_END };

            pp_text_sprintf(line, strtab(0x324), args);
        } else {
            const RdlArg args[] = { ARG_STR(player_name(me)), ARG_STR(&cars[0]), ARG_END };

            pp_text_sprintf(line, strtab(0x31C), args);
        }
        text_draw_wrapped(0xA0, 0x6E, 0xA0, 0x6E, -1, 0, line_addr);
    }

    pp_text_color_set(1);
    n = nplayers;
    for (i = 0; i < n; i++) {
        const HudAnchorRow *anchor;
        s32 x, y, mode, car;
        const u8 *name;

        if (elimination_rule != 0 && total_laps != NAT_AT(cars, i).laps_7E8)
            continue;
        if (NAT_AT(game_car, NAT_AT(cars, i).slot_7C6).place_locked_EF != 1)
            continue;
        anchor = &NAT_AT(wrong_way_anchor, n - 1);
        x = anchor->x[nat_idx(i, 4)];
        y = anchor->y[i];
        if (n == 4 && i >= 2)
            y += 12;
        if (NAT_AT(rumble_box, i) == 0) {
            s32 h = pp_text_line_height() * 3 / 2;
            arr_80116DE4_t *box = pp_ui_box_create(x - 0x45, y - h - 4, x + 0x45, h + y + 4, 0xC0, 0, i * 16, 1);
            u32 color_a = nat_f32_bits(NAT_AT(arr_80116148, i).unk_0);
            u32 color_b = (u32)NAT_AT(arr_80116148, i).unk_4;
            u8 first[4] = { (u8)(color_a >> 24), (u8)(color_a >> 16), (u8)(color_a >> 8), (u8)color_a };      /* the colours as the big-endian bytes of their words */
            u8 second[4] = { (u8)(color_b >> 24), (u8)(color_b >> 16), (u8)(color_b >> 8), (u8)color_b };

            NAT_AT(rumble_box, i) = nat_map_n64(box);
            pp_ui_box_text_pair_set(box, first, second);
        }
        mode = game_mode;
        name = player_name(i);
        car = (s32)((u32)NAT_AT(players, i).car >> 24);
        if (mode == 4) {
            const RdlArg args[] = { ARG_STR(name), ARG_INT(NAT_AT(stunt_scores, i).key), ARG_STR(strtab(0x208)), ARG_END };

            pp_text_sprintf(line, &hud_text[TEXT_FMT_STUNT_SCORE], args);
        } else if (mode == 5) {
            if (NAT_AT(lap_index, i) != 1) {
                const RdlArg args[] = { ARG_STR(name), ARG_STR(strtab(0x358)), ARG_END };

                pp_text_sprintf(line, &hud_text[TEXT_FMT_TRIAL_NAME], args);
            } else {
                u32 min, sec, ms;

                time_parts(NAT_AT(game_car, car).fintime, &min, &sec, &ms);
                {
                    const RdlArg args[] = { ARG_STR(name), ARG_STR(strtab(0x340)), ARG_INT(min), ARG_INT(sec), ARG_INT(ms), ARG_END };

                    pp_text_sprintf(line, &hud_text[TEXT_FMT_TRIAL_TIME], args);
                }
            }
        } else if (mode == 6) {
            const RdlArg args[] = { ARG_STR(name), ARG_INT(NAT_AT(game_car, i).pl_3a3), ARG_STR(strtab(0x208)), ARG_END };

            pp_text_sprintf(line, &hud_text[TEXT_FMT_BATTLE_COUNT], args);
        } else {
            s32 place = NAT_AT(game_car, car).place_EE;
            s32 laps = NAT_AT(cars, car).laps_7E8;
            const u8 *ordinal = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x6E) * 4u + (u32)place * 4u);

            const RdlArg pos_args[] = { ARG_INT(place + 1), ARG_STR(ordinal), ARG_END };
            const RdlArg panel_args[] = { ARG_STR(name), ARG_STR(pos_text), ARG_STR(time_text), ARG_END };

            pp_text_sprintf(pos_text, strtab(0x318), pos_args);
            if (total_laps != laps) {
                const RdlArg lap_args[] = { ARG_INT(laps), ARG_INT(total_laps), ARG_END };

                pp_text_sprintf(time_text, strtab(0x33C), lap_args);
            } else {
                u32 min, sec, ms;

                time_parts(NAT_AT(game_car, car).fintime, &min, &sec, &ms);
                {
                    const RdlArg time_args[] = { ARG_STR(strtab(0x340)), ARG_INT(min), ARG_INT(sec), ARG_INT(ms), ARG_END };

                    pp_text_sprintf(time_text, &hud_text[TEXT_FMT_BEST_TIME], time_args);
                }
            }
            pp_text_sprintf(line, &hud_text[TEXT_FMT_PANEL], panel_args);
        }
        text_draw_wrapped((s32)(s16)x, (s32)(s16)y, 0xA0, 0x6E, -1, 0, line_addr);
        n = nplayers;
    }
    pp_text_depth_set(-1.0f);
    justify_v = 3;
    justify = 0;
    nat_local_release(time_text);
    nat_local_release(pos_text);
    nat_local_release(line);
    return 1;
}

PPRet pp_thunk_hud_finish_panel_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_finish_panel_anim((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_finish_panel_anim = { "hud_finish_panel_anim", 0x80105EA8u, "i", 'i', 32, pp_thunk_hud_finish_panel_anim, 'o' };
