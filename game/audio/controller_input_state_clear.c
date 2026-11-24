/*
 * controller_input_state_clear — clears the controller input state.
 *
 * Takes the input lock, zeroes any_edge, any_repeat and any_cur, then for each of the four pads zeroes its pad_axes pair and its p1_cur_words,
 * latch, repeat and pad_edge_latched entries, and releases the lock.
 *
 * ROM: 0x800B6024 (276 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_lock_ids.h"

void pp_controller_input_state_clear(void)
{
    s32 i;

    nat_lock_take(NAT_LOCK_INPUT);
    any_cur = 0;
    any_repeat = 0;
    any_edge = 0;
    for (i = 0; i < 4; i++) {
        NAT_AT(pad_axes, i).h = 0.0f;
        NAT_AT(pad_axes, i).v = 0.0f;
        NAT_AT(p1_cur_words, i) = 0;
        NAT_AT(latch, i).buttons = 0;
        NAT_AT(repeat, i).buttons = 0;
        NAT_AT(pad_edge_latched, i) = 0;
    }
    nat_lock_give(NAT_LOCK_INPUT);
}
