/*
 * prompt_box_update — per-frame update of one player's prompt box.
 *
 * arg0 is the player; the boxes live at 0x80153FD8 + 88 * player, two 44-byte slots each. It finds the slot in use (claiming a
 * free one and setting the caller's flags when none is) and draws it according to its mode: a title with the player number,
 * the plain prompt text, controller-pak related messages and several timed messages (modes 10..14 wait on a deadline against
 * the retrace tick). Modes 5, 7 and 8 draw through prompt_box_title_two_options_draw, the text modes through prompt_box_title_draw. The
 * helpers toggle a slot's enable and mark it done.
 *
 * ROM: 0x800DD4AC (2552 bytes)
 * Native: the slots are prompt_boxes[player * 2 + slot] (PromptBox: the pressed word at +32 and the held word at +36 are the two pad words the function
 * copies in); the three flag arguments are `s8 *` to the caller's bytes (the thunk reads them into locals and writes the changed ones back) and the poll
 * argument is a function pointer (the thunk makes it a call of the address the caller passed); the 1,768-byte frame is a local byte array whose string
 * buffers the text callees fill (nat_frame_local gives the harness the address its slot had); the language strings are entries of the language tables
 * (lang_text.strs / .strings / .header, nat_str.h), the joiners and the title format arrays of the main segment's data; the text, sound, input and prompt-box callees
 * are called directly (under the harness NAT_CALL replays the recorded registry call with the N64 operands); sprintf and the queue lock (libultra messages) have no native
 * function and stay registry calls. A player outside the four is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

typedef s32 (*NatPromptPollFn)(void);

void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, NatPromptPollFn poll);
extern void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1);
extern void pp_prompt_box_mark_done(s32 arg1, s32 arg2);
extern void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, const u8 *buf);   /* frontend/prompt_box_title_two_options_draw.c */

#define FRAME 1768u

/* the address a string pointer has in the original (the replay of a recorded call passes it) */
#define N(p) nat_map_n64(p)
#define STRS(off) nat_str_entry(lang_text.strs, (off))
#define MENU(idx) nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, (idx)) * 4u)
#define MENU_NEXT(idx) nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, (idx)) * 4u + 4u)

/* the callees that now take pointers (the text and prompt-box files of frontend, the sound and input callees) */
extern u8 *pp_text_strcpy(u8 *destination, const u8 *source);
extern u8 *pp_text_strcat(u8 *destination, const u8 *source);
extern void pp_text_draw(s16 x, s16 y, const u8 *object);
extern s32 pp_text_width(const u8 *str, s16 maxlen);
extern void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
extern void pp_text_color_set(s32 mode);
extern s32 pp_text_font_set(s32 selection);
extern void pp_prompt_box_text_draw(s32 row, s32 col);
extern void pp_prompt_box_title_draw(s32 row, s32 col, const u8 *buf);
extern void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, const u8 *buf, const u8 *str1, const u8 *str2, const u8 *str3);
extern void pp_prompt_box_mode_clear(s32 arg0);
extern void pp_menu_input_sound_updown(s32 arg0);
extern u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
extern void pp_player_state_set(s32 player, s32 value);
extern void pp_player_mode_set(s32 player, s32 value);
extern void (process_inputs)(void);

/* the message queue that locks the text state (a libultra queue: no native function, registry calls) */
static u32 lock_n64(void)
{
    return nat_map_n64(&arr_801461C0[4]);
}

static void text_color(s32 mode)
{
    NAT_CALL(text_color_set(mode), pp_text_color_set(mode));
}

static void text_font(s32 sel)
{
    NAT_CALL((void)text_font_set(sel), (void)pp_text_font_set(sel));
}

static void text_at(s32 x, s32 y, const u8 *str)
{
    NAT_CALL(text_draw(x, y, N(str)), pp_text_draw((s16)x, (s16)y, str));
}

static s32 text_extent(const u8 *str)
{
    s32 w;

    NAT_CALL(w = text_width(N(str), -1), w = pp_text_width(str, -1));
    return w;
}

static void title_draw(s32 player, s32 idx, const u8 *buf)
{
    NAT_CALL(prompt_box_title_draw(player, idx, N(buf)), pp_prompt_box_title_draw(player, idx, buf));
}

/* the text of the slot's box drawn from its stored text */
static void box_text_draw(s32 player, s32 idx)
{
    NAT_CALL(prompt_box_text_draw(player, idx), pp_prompt_box_text_draw(player, idx));
}

/* The two-option box. The callee takes the title and finds the two option lines itself (the two further words of the original's call are never read by it); the replay of
 * the recorded call under the harness hands all six words. */
static void two_options_draw(const PromptBox *slot, s32 player, s32 idx, const u8 *title, const u8 *opt_a, const u8 *opt_b)
{
    NAT_CALL(pp_call_v(0x800DCDF4u, "iiiiii", "prompt_box_title_two_options_draw", 6, pp_ai((u32)slot->enabled), pp_ai((u32)player), pp_ai((u32)idx),
                       pp_ai(N(title)), pp_ai(N(opt_a)), pp_ai(N(opt_b))),
             pp_prompt_box_title_two_options_draw(slot->enabled, player, idx, title));
}

static void font_locked(s32 sel)
{
    rom_osRecvMesg(lock_n64(), 0, 1);
    text_font(sel);
    rom_osSendMesg(lock_n64(), 0, 0);
}

/* a two-part message: first string, joiner, second string */
static void compose(u8 *buf, const u8 *first, const u8 *joiner, const u8 *second)
{
    NAT_CALL(text_strcpy(N(buf), N(first)), (void)pp_text_strcpy(buf, first));
    NAT_CALL(text_strcat(N(buf), N(joiner)), (void)pp_text_strcat(buf, joiner));
    NAT_CALL(text_strcat(N(buf), N(second)), (void)pp_text_strcat(buf, second));
}

static void players_apply(const PromptBox *slot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        NAT_CALL(player_state_set(i, (s32)(s8)slot->primary[i]), pp_player_state_set(i, (s32)(s8)slot->primary[i]));
        NAT_CALL(player_mode_set(i, (s32)(s8)slot->secondary[i]), pp_player_mode_set(i, (s32)(s8)slot->secondary[i]));
    }
    NAT_CALL(process_inputs(), (process_inputs)());
}

void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, NatPromptPollFn poll)
{
    u8 frame[FRAME];
    PromptBox *slot = NULL;
    s32 idx = 1;
    s32 w;

    if (poll != NULL && poll() != 0) {
        NAT_CALL(prompt_box_mode_clear(player), pp_prompt_box_mode_clear(player));
    }
    /* the slot in use: the last one with a mode, else the last free one (which is claimed) */
    for (;;) {
        PromptBox *b = &NAT_AT(prompt_boxes, player * 2 + idx);

        if (b->mode != 0) {
            slot = b;
            break;
        }
        if (b->busy == 0) {
            b->busy = 1;
            *done = 1;
            *flag_b = 0;
            *flag_a = 0;
            players_apply(b);
            return;
        }
        if (--idx < 0) {
            return;
        }
    }
    memset(frame, 0, sizeof frame);
    (void)nat_frame_local(frame, sizeof frame, FRAME, 0);
    slot->unk_20 = (s32)any_edge;
    slot->held = (s32)any_cur;
    font_locked(11);
    text_color(1);
    font_locked(11);
    text_color(1);
    rom_sprintf(N(frame), N(prompt_player_fmt), player + 1);
    w = text_extent(frame);
    text_at((s32)(s16)((u32)(s32)(s16)(slot->arg[2] / 2 + slot->arg[0]) - ((u32)w >> 1)), (s32)slot->arg[1], frame);
    switch (slot->mode) {
    case 1: {
        s16 a2 = slot->arg[2];
        s16 v1 = (s16)(slot->arg[3] - 20);

        pp_prompt_box_toggle_enable(player, idx);
        font_locked(11);
        text_color(1);
        compose(frame + 76, STRS(404), prompt_join_mode_1, STRS(408));
        justify = 1;
        justify_v = 1;
        NAT_CALL(text_draw_wrapped((s32)(s16)(a2 / 2 + slot->arg[0]), (s32)(s16)(v1 / 2 + slot->arg[1] + 20), a2, v1, (s32)(s16)-1, 0, N(frame + 76)),
                 pp_text_draw_wrapped((s16)(a2 / 2 + slot->arg[0]), (s16)(v1 / 2 + slot->arg[1] + 20), a2, v1, -1, 0, frame + 76));
        justify_v = 3;
        justify = 0;
        font_locked(11);
        break;
    }
    case 2:
        if (!(gstate & 2080636926u)) {
            pp_prompt_box_toggle_enable(player, idx);
        } else {
            pp_prompt_box_mark_done(player, idx);
        }
        box_text_draw(player, idx);
        break;
    case 3:
        pp_prompt_box_toggle_enable(player, idx);
        compose(frame + 372, slot->present == 0 ? STRS(428) : STRS(424), prompt_join_mode_3, STRS(432));
        two_options_draw(slot, player, idx, frame + 372, MENU(50), STRS(944));
        break;
    case 4:
        pp_prompt_box_mark_done(player, idx);
        compose(frame + 700, STRS(436), prompt_join_mode_4, STRS(440));
        title_draw(player, idx, frame + 700);
        break;
    case 15:
        pp_prompt_box_mark_done(player, idx);
        compose(frame + 972, STRS(444), prompt_join_mode_15, STRS(408));
        title_draw(player, idx, frame + 972);
        break;
    case 5:
    case 7:
        pp_prompt_box_toggle_enable(player, idx);
        two_options_draw(slot, player, idx, STRS(444), MENU_NEXT(52), STRS(944));
        break;
    case 8:
        pp_prompt_box_toggle_enable(player, idx);
        two_options_draw(slot, player, idx, STRS(448), MENU(48), MENU_NEXT(48));
        break;
    case 6:
        pp_prompt_box_toggle_enable(player, idx);
        compose(frame + 1236, STRS(452), prompt_join_mode_6, STRS(456));
        title_draw(player, idx, frame + 1236);
        break;
    case 9:
        pp_prompt_box_mark_done(player, idx);
        compose(frame + 1500, STRS(460), prompt_join_mode_9, STRS(440));
        title_draw(player, idx, frame + 1500);
        break;
    case 10:
        if (slot->unk_20 & 2048) {
            NAT_CALL(menu_input_sound_updown(slot->unk_20), pp_menu_input_sound_updown(slot->unk_20));
            if (slot->enabled != 0) {
                slot->enabled = 0;
                slot->unk_2 = 1;
            } else if (slot->unk_2 != 0) {
                slot->unk_2 = 0;
            } else {
                slot->enabled = 1;
            }
        }
        if (slot->unk_20 & 1024) {
            NAT_CALL(menu_input_sound_updown(slot->unk_20), pp_menu_input_sound_updown(slot->unk_20));
            if (slot->enabled != 0) {
                slot->enabled = 0;
            } else if (slot->unk_2 != 0) {
                slot->unk_2 = 0;
                slot->enabled = 1;
            } else {
                slot->unk_2 = 1;
            }
        }
        if (slot->unk_20 & 2) {
            NAT_CALL((void)snd_play(37, 0, 1, 0), (void)pp_snd_play(37, 0, 1, 0));
            slot->busy = 1;
        }
        NAT_CALL(prompt_box_title_three_options_draw(slot->enabled, player, idx, slot->unk_2, N(STRS(472)), N(STRS(944)), N(MENU(52)), N(MENU_NEXT(52))),
                 pp_prompt_box_title_three_options_draw(slot->enabled, player, idx, slot->unk_2, STRS(472), STRS(944), MENU(52), MENU_NEXT(52)));
        break;
    case 11:
        if ((u32)slot->deadline < (u32)sched.retrace_count) {
            slot->busy = 1;
        }
        title_draw(player, idx, STRS(476));
        break;
    case 12:
        if ((u32)slot->deadline < (u32)sched.retrace_count) {
            slot->busy = 1;
        }
        title_draw(player, idx, STRS(480));
        break;
    case 13:
        if ((u32)slot->deadline < (u32)sched.retrace_count) {
            slot->busy = 1;
        }
        title_draw(player, idx, STRS(484));
        break;
    case 14:
        slot->busy = 1;
        break;
    default:
        break;
    }
    nat_local_release(frame);
    *done = slot->busy;
    if (slot->busy != 0) {
        slot->mode = 0;
        *flag_a = slot->enabled;
        *flag_b = slot->unk_2;
        players_apply(slot);
    }
}

/* the poll callback of the caller: a computed call of the address it passed (an overlay routine, no arguments, an integer result) */
static u32 poll_target;
static s32 poll_call(void)
{
    return (s32)pp_call_i(poll_target, "", "indirect", 0);
}

PPRet pp_thunk_prompt_box_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s8 va = (s8)nt_rd8(a[1].v.i), vb = (s8)nt_rd8(a[2].v.i), vd = (s8)nt_rd8(a[3].v.i);
    s8 oa = va, ob = vb, od = vd;

    poll_target = a[4].v.i;
    pp_prompt_box_update((s32)a[0].v.i, &va, &vb, &vd, a[4].v.i != 0 ? poll_call : NULL);
    if (va != oa) nt_wr8(a[1].v.i, (u8)va);
    if (vb != ob) nt_wr8(a[2].v.i, (u8)vb);
    if (vd != od) nt_wr8(a[3].v.i, (u8)vd);
    return r;
}
const PPPortInfo pp_info_prompt_box_update = { "prompt_box_update", 0x800DD4ACu, "iiiii", 'v', 32, pp_thunk_prompt_box_update, 'o' };
