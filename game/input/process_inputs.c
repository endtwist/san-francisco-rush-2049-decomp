/*
 * process_inputs — copies each local player's pad state into the player records.
 *
 * Calls controller_poll, then for each of the four player records (0x8014A118, 76 bytes each) copies the pad's current
 * buttons, previous buttons, newly pressed buttons and the two stick axes from the pad word tables
 * (0x80156978, 0x80156998, 0x80143A00, 0x80156958) selected by the record's port byte (+1). Records whose port is 5
 * (no pad) or whose index is at or beyond num_humans (0x8014A108) get zeros.
 *
 * ROM: 0x800C997C (356 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "input/pad_homes.h"
#include "rom_calls.h"

#undef process_inputs   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void process_inputs(void);
void pp_controller_poll(void);

void process_inputs(void)
{
    s32 player;
    pp_controller_poll();
    for (player = 0; player < 4; player++) {
        PlayerRec *record = &players[NAT_IDX(player, 4)];
        if (record->port == 5 || player >= num_humans) {
            record->cur = 0;
            record->edge = 0;
            record->repeat = 0;
            record->sx = 0.0f;
            record->sy = 0.0f;
        } else {
            s32 sel = record->port;
            record->cur = pad_p1_cur(sel);
            record->edge = unk_80156998[NAT_IDX(sel, 4)];
            record->repeat = repeat[NAT_IDX(sel, 5)].buttons;
            record->sx = pad_axis_h(sel);
            record->sy = pad_axis_v(sel);
        }
    }
}

PPRet pp_thunk_process_inputs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    process_inputs();
    return r;
}
const PPPortInfo pp_info_process_inputs = { "process_inputs", 0x800C997Cu, "", 'v', 32, pp_thunk_process_inputs, 'g' };
