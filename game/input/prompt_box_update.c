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
 * buffers the text callees fill (they still take N64 addresses: nat_frame_local); the language strings are entries of the language tables
 * (lang_text.strs / .strings / .header, nat_str.h) handed to the callees as the N64 addresses they hold; the toggle and the mark-done helpers are the
 * converted functions of their own files. The callees that take N64 addresses stay registry calls. A player outside the four is a fault (NAT_AT).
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

#define LOCK 0x801461D0u
#define FRAME 1768u
/* the joiners and the format of the ROM data the original concatenated and formatted with */
#define STR_PLAYER_FMT 0x80121060u
#define STR_CAT_1 0x80121070u
#define STR_CAT_3 0x80121074u
#define STR_CAT_4 0x80121078u
#define STR_CAT_6 0x8012107Cu
#define STR_CAT_9 0x80121080u
#define STR_CAT_15 0x80121088u

/* the address of a string buffer in the frame the original had (the callees take N64 addresses; the harness accepts any stack address for them) */
#define FB(off) (fa + (off))
#define STRS(off) nat_be32(lang_text.strs, (off))
#define MENU(idx) nat_be32(lang_text.strings, (u32)nat_be16(lang_text.header, (idx)) * 4u)
#define MENU_NEXT(idx) nat_be32(lang_text.strings, (u32)nat_be16(lang_text.header, (idx)) * 4u + 4u)

/* The two-option box. The callee takes the title and finds the two option lines itself (the two further words of the original's call are never read by it); the replay of
 * the recorded call under the harness hands all six words. */
#define TWO_OPTIONS_DRAW(slot, player, idx, title_n64, title, opt_a, opt_b) \
    NAT_CALL(pp_call_v(0x800DCDF4u, "iiiiii", "prompt_box_title_two_options_draw", 6, pp_ai((u32)(slot)->enabled), pp_ai((u32)(player)), pp_ai((u32)(idx)), \
                       pp_ai(title_n64), pp_ai(opt_a), pp_ai(opt_b)), \
             pp_prompt_box_title_two_options_draw((slot)->enabled, (player), (idx), (title)))

static void font_locked(s32 sel)
{
    rom_osRecvMesg(LOCK, 0, 1);
    text_font_set(sel);
    rom_osSendMesg(LOCK, 0, 0);
}

/* a two-part message: first string, joiner, second string */
static void compose(u32 buf, u32 first, u32 joiner, u32 second)
{
    text_strcpy(buf, first);
    text_strcat(buf, joiner);
    text_strcat(buf, second);
}

static void players_apply(const PromptBox *slot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        player_state_set(i, (s32)(s8)slot->primary[i]);
        player_mode_set(i, (s32)(s8)slot->secondary[i]);
    }
    process_inputs();
}

void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, NatPromptPollFn poll)
{
    u8 frame[FRAME];
    u32 fa;
    PromptBox *slot = NULL;
    s32 idx = 1;
    s32 w;

    if (poll != NULL && poll() != 0) {
        prompt_box_mode_clear(player);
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
    fa = nat_frame_local(frame, sizeof frame, FRAME, 0);
    slot->unk_20 = (s32)any_edge;
    slot->held = (s32)any_cur;
    font_locked(11);
    text_color_set(1);
    font_locked(11);
    text_color_set(1);
    rom_sprintf(FB(0), STR_PLAYER_FMT, player + 1);
    w = text_width(FB(0), -1);
    text_draw((s32)(s16)((u32)(s32)(s16)(slot->arg[2] / 2 + slot->arg[0]) - ((u32)w >> 1)), (s32)slot->arg[1], FB(0));
    switch (slot->mode) {
    case 1: {
        s16 a2 = slot->arg[2];
        s16 v1 = (s16)(slot->arg[3] - 20);

        pp_prompt_box_toggle_enable(player, idx);
        font_locked(11);
        text_color_set(1);
        compose(FB(76), STRS(404), STR_CAT_1, STRS(408));
        justify = 1;
        justify_v = 1;
        text_draw_wrapped((s32)(s16)(a2 / 2 + slot->arg[0]), (s32)(s16)(v1 / 2 + slot->arg[1] + 20), a2, v1, (s32)(s16)-1, 0, FB(76));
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
        prompt_box_text_draw(player, idx);
        break;
    case 3:
        pp_prompt_box_toggle_enable(player, idx);
        compose(FB(372), slot->present == 0 ? STRS(428) : STRS(424), STR_CAT_3, STRS(432));
        TWO_OPTIONS_DRAW(slot, player, idx, FB(372), frame + 372, MENU(50), STRS(944));
        break;
    case 4:
        pp_prompt_box_mark_done(player, idx);
        compose(FB(700), STRS(436), STR_CAT_4, STRS(440));
        prompt_box_title_draw(player, idx, FB(700));
        break;
    case 15:
        pp_prompt_box_mark_done(player, idx);
        compose(FB(972), STRS(444), STR_CAT_15, STRS(408));
        prompt_box_title_draw(player, idx, FB(972));
        break;
    case 5:
    case 7:
        pp_prompt_box_toggle_enable(player, idx);
        TWO_OPTIONS_DRAW(slot, player, idx, STRS(444), nat_str_entry(lang_text.strs, 444), MENU_NEXT(52), STRS(944));
        break;
    case 8:
        pp_prompt_box_toggle_enable(player, idx);
        TWO_OPTIONS_DRAW(slot, player, idx, STRS(448), nat_str_entry(lang_text.strs, 448), MENU(48), MENU_NEXT(48));
        break;
    case 6:
        pp_prompt_box_toggle_enable(player, idx);
        compose(FB(1236), STRS(452), STR_CAT_6, STRS(456));
        prompt_box_title_draw(player, idx, FB(1236));
        break;
    case 9:
        pp_prompt_box_mark_done(player, idx);
        compose(FB(1500), STRS(460), STR_CAT_9, STRS(440));
        prompt_box_title_draw(player, idx, FB(1500));
        break;
    case 10:
        if (slot->unk_20 & 2048) {
            menu_input_sound_updown(slot->unk_20);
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
            menu_input_sound_updown(slot->unk_20);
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
            snd_play(37, 0, 1, 0);
            slot->busy = 1;
        }
        prompt_box_title_three_options_draw(slot->enabled, player, idx, slot->unk_2, STRS(472), STRS(944), MENU(52), MENU_NEXT(52));
        break;
    case 11:
        if ((u32)slot->deadline < (u32)tick) {
            slot->busy = 1;
        }
        prompt_box_title_draw(player, idx, STRS(476));
        break;
    case 12:
        if ((u32)slot->deadline < (u32)tick) {
            slot->busy = 1;
        }
        prompt_box_title_draw(player, idx, STRS(480));
        break;
    case 13:
        if ((u32)slot->deadline < (u32)tick) {
            slot->busy = 1;
        }
        prompt_box_title_draw(player, idx, STRS(484));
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
