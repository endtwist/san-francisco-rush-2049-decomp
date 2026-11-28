/*
 * player_state_set -- sets the enable flag of one player, or of all four with -1 (native version; the worked example of
 * plans/native-conversion.md and a scratch proof of tools/native/diffcheck, never part of game/).
 *
 * Native types: or_enable[] is the array of four flag bytes of game/native/types.h.
 *
 * ROM: 0x800C9158 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"

void player_state_set(s32 player, s32 value);

void player_state_set(s32 player, s32 value)
{
    s32 i;
    if (player == -1) {
        for (i = 0; i < 4; i++) {
            or_enable[i].enabled = (s8)value;
        }
    } else if (player < 4) {
        or_enable[player].enabled = (s8)value;
    }
}

PPRet pp_thunk_player_state_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    player_state_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_state_set = { "player_state_set", 0x800C9158u, "ii", 'v', 32, pp_thunk_player_state_set, 'g' };
