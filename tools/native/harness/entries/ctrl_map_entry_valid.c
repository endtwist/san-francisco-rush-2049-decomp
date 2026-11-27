/*
 * ctrl_map_entry_valid -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the binding rows as a parameter; the original read the player's rows from the state, and the callers (fe10_mainui) pass the
 * control configuration table. The entry hands it over the same way.
 */
#include "../tools/native/harness/nat_thunk.h"

typedef struct ControlRows {
    s8 b[50];
} ControlRows;

s32 ctrl_map_entry_valid(s8 car, const ControlRows *rows);

static PPRet dc_thunk_ctrl_map_entry_valid(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    r.i = (u32)ctrl_map_entry_valid((s8)a[0].v.i, (const ControlRows *)ctrl_config);
    return r;
}
const PPPortInfo dc_info_ctrl_map_entry_valid = { "ctrl_map_entry_valid", 0x800D8078u, "i", 'i', 32, dc_thunk_ctrl_map_entry_valid, 'g' };
