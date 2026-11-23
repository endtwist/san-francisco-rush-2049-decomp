/*
 * player_state_get — returns one player's resource slot state.
 *
 * Reads the state byte (slot +1) of player index's resource slot; the 20-byte
 * slot entries are the table arr_80156D38. It calls res_debug_hook first, which has no
 * effect in this build.
 *
 * Native: the slots are arr_80156D38[] (ResSlot, 20 bytes each, 64 of them); the call to res_debug_hook, an empty function in this
 * build, is dropped.
 *
 * ROM: 0x800AC898 (60 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

s8 player_state_get(s32 index);

/* player_state_get @ 0x800AC898 */
s8 player_state_get(s32 index)
{
    return arr_80156D38[NAT_IDX(index, 64)].loaded;
}

PPRet pp_thunk_player_state_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)(s32)player_state_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_player_state_get = { "player_state_get", 0x800AC898u, "i", 'i', 8, pp_thunk_player_state_get, 'g' };
