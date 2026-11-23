/*
 * controller_input_state_clear — clears the controller input state.
 *
 * Takes the input lock (queue 0x801497A8), zeroes any_edge (0x8015694C),
 * any_repeat (0x80149784) and any_cur (0x80156944), then for each of the four
 * pads zeroes the two floats at 0x80156958 + 8 * i and the words at 0x80149B10,
 * 0x80143A00, 0x80156978 and 0x80156998 (four entries each), and releases the
 * lock. Nothing here concerns occlusion.
 *
 * ROM: 0x800B6024 (276 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_lock_ids.h"
#include "rom_calls.h"

void pp_controller_input_state_clear(void);

void pp_controller_input_state_clear(void)
{
    s32 i;

    nat_lock_take(NAT_LOCK_INPUT);
    any_cur = 0;
    any_repeat = 0;
    any_edge = 0;
    /* the four f32 pairs at 0x80156958 (pad_axes) and the four words at 0x80156978 (p1_cur_words) */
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

PPRet pp_thunk_controller_input_state_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_input_state_clear();
    return r;
}
const PPPortInfo pp_info_controller_input_state_clear = { "controller_input_state_clear", 0x800B6024u, "", 'v', 32, pp_thunk_controller_input_state_clear, 'g' };
