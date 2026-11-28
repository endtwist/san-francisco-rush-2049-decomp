/*
 * controller_input_state_clear — clears the controller input state.
 *
 * Takes the input lock, zeroes any_edge, any_repeat and any_cur, then for each of the four pads zeroes its pad_axes pair and its p1_cur_words,
 * latch, repeat and pad_edge_latched entries, and releases the lock.
 *
 * ROM: 0x800B6024 (276 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/mutex_ids.h"

void controller_input_state_clear(void)
{
    s32 i;

    mutex_take(MUTEX_INPUT);
    any_cur = 0;
    any_repeat = 0;
    any_edge = 0;
    for (i = 0; i < 4; i++) {
        ARRAY_AT(pad_axes, i).h = 0.0f;
        ARRAY_AT(pad_axes, i).v = 0.0f;
        ARRAY_AT(p1_cur_words, i) = 0;
        ARRAY_AT(latch, i).buttons = 0;
        ARRAY_AT(repeat, i).buttons = 0;
        ARRAY_AT(pad_edge_latched, i) = 0;
    }
    mutex_give(MUTEX_INPUT);
}
