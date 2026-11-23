/*
 * prompt_box_update — per-frame update of one player's prompt box.
 *
 * `player` is the player; each player has two prompt boxes. It finds the box in use (claiming a free one and setting the caller's
 * flags when none is) and draws it according to its mode: a title with the player number, the plain prompt text, Controller Pak
 * related messages and several timed messages (modes 11..13 wait on a deadline against the retrace tick). Modes 3, 5, 7 and 8 draw
 * through prompt_box_title_two_options_draw, mode 10 through the three-option draw, the text modes through prompt_box_title_draw.
 * The player-mode helpers toggle a box's enable and mark it done. `poll` (may be NULL) is asked first and clears the box's mode when it
 * answers nonzero. A player outside the four is a fault.
 *
 * ROM: 0x800DD4AC (2552 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_lock_ids.h"

typedef s32 (*NatPromptPollFn)(void);

int nat_sprintf(char *dst, const char *fmt, ...);   /* native/nat_host.c */
void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, NatPromptPollFn poll);
extern void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1);
extern void pp_prompt_box_mark_done(s32 arg1, s32 arg2);
extern void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, const u8 *buf);   /* frontend/prompt_box_title_two_options_draw.c */

#define FRAME 1768u

#define STRS(off) nat_str_entry(lang_text.strs, (off))
#define MENU(idx) nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, (idx)) * 4u)
#define MENU_NEXT(idx) nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, (idx)) * 4u + 4u)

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

static void text_at(s32 x, s32 y, const u8 *str)
{
    pp_text_draw((s16)x, (s16)y, str);
}

static s32 text_extent(const u8 *str)
{
    s32 w;

    w = pp_text_width(str, -1);
    return w;
}

/* The two-option box: the callee takes the title and finds the two option lines itself. */
static void two_options_draw(const PromptBox *slot, s32 player, s32 idx, const u8 *title, const u8 *opt_a, const u8 *opt_b)
{
    pp_prompt_box_title_two_options_draw(slot->enabled, player, idx, title);
}

static void font_locked(s32 sel)
{
    nat_lock_take(NAT_LOCK_FONT);
    (void)pp_text_font_set(sel);
    nat_lock_give(NAT_LOCK_FONT);
}

/* a two-part message: first string, joiner, second string */
static void compose(u8 *buf, const u8 *first, const u8 *joiner, const u8 *second)
{
    (void)pp_text_strcpy(buf, first);
    (void)pp_text_strcat(buf, joiner);
    (void)pp_text_strcat(buf, second);
}

static void players_apply(const PromptBox *slot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        pp_player_state_set(i, (s32)(s8)slot->primary[i]);
        pp_player_mode_set(i, (s32)(s8)slot->secondary[i]);
    }
    (process_inputs)();
}

void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, NatPromptPollFn poll)
{
    u8 frame[FRAME];
    PromptBox *slot = NULL;
    s32 idx = 1;
    s32 w;

    if (poll != NULL && poll() != 0) {
        pp_prompt_box_mode_clear(player);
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
    slot->edge = (s32)any_edge;
    slot->held = (s32)any_cur;
    font_locked(11);
    pp_text_color_set(1);
    font_locked(11);
    pp_text_color_set(1);
    nat_sprintf((char *)frame, (const char *)prompt_player_fmt, player + 1);
    w = text_extent(frame);
    text_at((s32)(s16)((u32)(s32)(s16)(slot->arg[2] / 2 + slot->arg[0]) - ((u32)w >> 1)), (s32)slot->arg[1], frame);
    switch (slot->mode) {
    case 1: {
        s16 a2 = slot->arg[2];
        s16 v1 = (s16)(slot->arg[3] - 20);

        pp_prompt_box_toggle_enable(player, idx);
        font_locked(11);
        pp_text_color_set(1);
        compose(frame + 76, STRS(404), prompt_join_mode_1, STRS(408));
        justify = 1;
        justify_v = 1;
        pp_text_draw_wrapped((s16)(a2 / 2 + slot->arg[0]), (s16)(v1 / 2 + slot->arg[1] + 20), a2, v1, -1, 0, frame + 76);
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
        pp_prompt_box_text_draw(player, idx);
        break;
    case 3:
        pp_prompt_box_toggle_enable(player, idx);
        compose(frame + 372, slot->present == 0 ? STRS(428) : STRS(424), prompt_join_mode_3, STRS(432));
        two_options_draw(slot, player, idx, frame + 372, MENU(50), STRS(944));
        break;
    case 4:
        pp_prompt_box_mark_done(player, idx);
        compose(frame + 700, STRS(436), prompt_join_mode_4, STRS(440));
        pp_prompt_box_title_draw(player, idx, frame + 700);
        break;
    case 15:
        pp_prompt_box_mark_done(player, idx);
        compose(frame + 972, STRS(444), prompt_join_mode_15, STRS(408));
        pp_prompt_box_title_draw(player, idx, frame + 972);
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
        pp_prompt_box_title_draw(player, idx, frame + 1236);
        break;
    case 9:
        pp_prompt_box_mark_done(player, idx);
        compose(frame + 1500, STRS(460), prompt_join_mode_9, STRS(440));
        pp_prompt_box_title_draw(player, idx, frame + 1500);
        break;
    case 10:
        if (slot->edge & 2048) {
            pp_menu_input_sound_updown(slot->edge);
            if (slot->enabled != 0) {
                slot->enabled = 0;
                slot->option_b_selected = 1;
            } else if (slot->option_b_selected != 0) {
                slot->option_b_selected = 0;
            } else {
                slot->enabled = 1;
            }
        }
        if (slot->edge & 1024) {
            pp_menu_input_sound_updown(slot->edge);
            if (slot->enabled != 0) {
                slot->enabled = 0;
            } else if (slot->option_b_selected != 0) {
                slot->option_b_selected = 0;
                slot->enabled = 1;
            } else {
                slot->option_b_selected = 1;
            }
        }
        if (slot->edge & 2) {
            (void)pp_snd_play(37, 0, 1, 0);
            slot->busy = 1;
        }
        pp_prompt_box_title_three_options_draw(slot->enabled, player, idx, slot->option_b_selected, STRS(472), STRS(944), MENU(52), MENU_NEXT(52));
        break;
    case 11:
        if ((u32)slot->deadline < (u32)sched.retrace_count) {
            slot->busy = 1;
        }
        pp_prompt_box_title_draw(player, idx, STRS(476));
        break;
    case 12:
        if ((u32)slot->deadline < (u32)sched.retrace_count) {
            slot->busy = 1;
        }
        pp_prompt_box_title_draw(player, idx, STRS(480));
        break;
    case 13:
        if ((u32)slot->deadline < (u32)sched.retrace_count) {
            slot->busy = 1;
        }
        pp_prompt_box_title_draw(player, idx, STRS(484));
        break;
    case 14:
        slot->busy = 1;
        break;
    default:
        break;
    }
    *done = slot->busy;
    if (slot->busy != 0) {
        slot->mode = 0;
        *flag_a = slot->enabled;
        *flag_b = slot->option_b_selected;
        players_apply(slot);
    }
}
