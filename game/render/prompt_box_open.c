/*
 * prompt_box_open — opens a timed prompt box for a player.
 *
 * The first call clears all slots (4 players x 2 slots of 44 bytes at
 * 0x80153FD8). A call picks the player's first free slot (mode 0) and fills it:
 * mode, the four arguments as s16, a deadline of three seconds (3 * the float at
 * 0x8002AFB4, added to the tick counter), a snapshot of each pad's enable and
 * stick/d-pad state, and the player's present flag. It then sets every player's
 * state and mode to 0 through player_state_set / player_mode_set and sets the
 * opened player (or, for modes 1 and 2, all players) to 1. Mode 10 also sets
 * 0x80116DB4. If both of the player's slots are busy the slot index runs to 2
 * and the write lands in the next player's first slot.
 *
 * ROM: 0x800DDFAC (608 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
s8 in_any_enable_get(s32 port);
s8 in_stick_dpad_get(s32 port);
void pp_player_state_set(s32 player, s32 value);
void pp_player_mode_set(s32 player, s32 value);

/* Opens a prompt box for `player` (two boxes per player in one table of eight). The first call clears the table (every box busy, mode 0). The box
 * is the player's first box with mode 0; when both are taken the index runs to 2 and the box is the next player's first (a fault for player 3:
 * the ROM writes past the table there). It gets the mode, a deadline three seconds ahead, the state of the four pads, the player's rumble pak
 * flag and the four arguments; then the players' state and mode are reset and the opened player (every player for modes 1 and 2) is set. */
void prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5)
{
    PromptBox *box;
    s32 i;
    s32 j;

    if (mode == 10)
        prompt_mode10_opened = 1;
    if (!prompt_boxes_inited) {
        for (j = 0; j < 4; j++) {
            for (i = 0; i < 2; i++) {
                prompt_boxes[j * 2 + i].mode = 0;
                prompt_boxes[j * 2 + i].busy = 1;
            }
        }
        prompt_boxes_inited = 1;
    }
    for (j = 0; j < 2; j++) {
        if (NAT_AT(prompt_boxes, player * 2 + j).mode == 0)
            break;
    }
    box = &NAT_AT(prompt_boxes, player * 2 + j);
    box->busy = 0;
    box->deadline = (u32)pp_f2i_s32(3.0f * ticks_per_sec) + (u32)sched.retrace_count;
    box->enabled = 1;
    box->option_b_selected = 0;
    box->mode = mode;
    for (i = 0; i < 4; i++) {
        box->primary[i] = (u8)(s8)in_any_enable_get(i);
        box->secondary[i] = (u8)(s8)in_stick_dpad_get(i);
        box->previous[i] = 0;
    }
    pp_player_state_set(-1, 0);
    pp_player_mode_set(-1, 0);
    if (mode == 1) {
        pp_player_state_set(-1, 1);
        pp_player_mode_set(-1, 1);
    } else {
        box->player = (s8)player;
        if (mode == 2) {
            pp_player_state_set(-1, 1);
            pp_player_mode_set(-1, 1);
        } else {
            pp_player_state_set(box->player, 1);
            pp_player_mode_set(box->player, 1);
        }
    }
    box->arg[0] = (s16)arg2;
    box->present = NAT_AT(paks, player).rumble_pak;
    box->arg[1] = (s16)arg3;
    box->arg[2] = (s16)arg4;
    box->arg[3] = (s16)arg5;
}

PPRet pp_thunk_prompt_box_open(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    prompt_box_open((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_open = { "prompt_box_open", 0x800DDFACu, "iiiiii", 'v', 32, pp_thunk_prompt_box_open, 'g' };
