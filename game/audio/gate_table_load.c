/*
 * gate_table_load — copies the checkpoint header, resets section state.
 *
 * Copies 812 bytes from *0x80153F20 to cp_hdr (0x80151CE8). The three selected
 * section fields (+2, +4, +6) start at -1 and the limit (+0) is set to 90. Over
 * the sections (80-byte records from +12, count at +8) the first one with flag
 * bit 4 becomes selected_a (+2), bit 1 selected_b (+4) and bit 2 selected_c
 * (+6). Every section's 20 s16 cells (+34) are cleared and both of its timers
 * (+30, +32) are set to 45. A selection still negative afterwards becomes 0.
 *
 * ROM: 0x800BADE0 (388 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include <assert.h>
#include "rom_calls.h"

void pp_gate_table_load(void);

/* The 20 s16 cells of a section (+34 .. +73): the model has them as Checkpoint members up to +55 and as checkpoint_cells_tail after. */
static void checkpoint_cells_clear(s32 i)
{
    Checkpoint *c = &checkpoints[i];
    s32 j;
    c->node = 0;
    c->first_point_24_ = 0;
    for (j = 0; j < 3; j++)
        c->raw_26[j] = 0;
    c->second_point = 0;
    for (j = 0; j < 4; j++)
        c->raw_2E[j] = 0;
    c->index = 0;
    for (j = 0; j < 9; j++)
        checkpoint_cells_tail[i].cell[j] = 0;
}

void pp_gate_table_load(void)
{
    s16 i;
    rom_memcpy(nat_map_n64(&cp_hdr), track_blob, 812);
    cp_hdr.arming_checkpoint = -1;
    cp_hdr.loop_checkpoint = cp_hdr.arming_checkpoint;
    cp_hdr.finish_checkpoint = cp_hdr.loop_checkpoint;
    cp_hdr.unk_0 = 90;
    assert(cp_hdr.count <= (s32)(sizeof checkpoints / sizeof checkpoints[0]));
    for (i = 0; i < cp_hdr.count; i++) {
        if (cp_hdr.finish_checkpoint < 0 && (checkpoints[i].flags & 1))
            cp_hdr.finish_checkpoint = i;
        if (cp_hdr.loop_checkpoint < 0 && (checkpoints[i].flags & 4))
            cp_hdr.loop_checkpoint = i;
        if (cp_hdr.arming_checkpoint < 0 && (checkpoints[i].flags & 2))
            cp_hdr.arming_checkpoint = i;
        checkpoint_cells_clear(i);
        checkpoints[i].timer_b = 45;
        checkpoints[i].timer_a = checkpoints[i].timer_b;
    }
    if (cp_hdr.finish_checkpoint < 0)
        cp_hdr.finish_checkpoint = 0;
    if (cp_hdr.loop_checkpoint < 0)
        cp_hdr.loop_checkpoint = 0;
    if (cp_hdr.arming_checkpoint < 0)
        cp_hdr.arming_checkpoint = 0;
}

PPRet pp_thunk_gate_table_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gate_table_load();
    return r;
}
const PPPortInfo pp_info_gate_table_load = { "gate_table_load", 0x800BADE0u, "", 'v', 32, pp_thunk_gate_table_load, 'g' };
