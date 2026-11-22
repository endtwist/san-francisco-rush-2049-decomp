/*
 * controls_map_apply — loads each local player's control bindings from their saved configuration.
 *
 * For each of the num_humans player records (0x8014A118, 76 bytes) it picks a ten-byte configuration row: the default row
 * (0x8013C228) when mode is nonzero, else the player's row at 0x8013C068 + 10 * port. If the port's changed flag
 * (0x80139300[port]) is set it is cleared and the row is saved with profile_ctrl_config_set to the player's profile handle
 * (and to the per-port save slot 0x80146150 when there is no handle or mode is set). Finally each of the ten bindings of the
 * record (+0x18) is looked up from its configuration byte in the button table 0x801118E4.
 *
 * Native: the rows are ctrl_config[port].values (the default row unk_8013C228) of the model, the changed flags controls_changed, the player records
 * players[]; the ten bindings of a record are the ten consecutive words gas .. btn731 (+0x18..+0x3C, asserted below). profile_ctrl_config_set is a direct call
 * with the typed handle; its row argument is still the address of the row until that callee takes it typed (the save lane owns it).
 *
 * ROM: 0x800D7E88 (496 bytes)
 * dc-direct: 0x800CCE5C=save/profile_ctrl_config_set.c
 */
#include "pp_rt.h"
#include <stddef.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"

void pp_profile_ctrl_config_set(ProfileRef *arg0, u32 arg1);   /* arg1: the address of the 11 control bytes until the callee takes them typed */

void pp_controls_map_apply(s32 mode);

_Static_assert(offsetof(PlayerRec, btn731) - offsetof(PlayerRec, gas) == 9 * sizeof(u32), "the ten bindings of a player record are consecutive words");

/* the player's port: byte 1 of the first word of the record (big-endian), the selector of its configuration row */
static u32 player_port(const PlayerRec *player)
{
    return ((u32)player->car >> 16) & 0xFFu;
}

void pp_controls_map_apply(s32 mode)
{
    s32 n = num_humans;
    s32 p;
    s32 i;
    for (p = 0; p < n; p++) {
        PlayerRec *player = &players[NAT_IDX(p, 4)];
        u32 port = player_port(player);
        const s8 *config = mode ? (const s8 *)unk_8013C228 : ctrl_config[NAT_IDX(port, 4)].values;
        u32 *bindings = &player->gas;
        if (port != 5 && controls_changed[NAT_IDX(port, 8)] != 0) {
            controls_changed[port] = 0;
            if (player->handle_48 != NULL)
                pp_profile_ctrl_config_set((ProfileRef *)player->handle_48, nat_map_n64(config));
            if (player->handle_48 == NULL || mode)
                pp_profile_ctrl_config_set((ProfileRef *)&default_car[NAT_IDX(port, 4)], nat_map_n64(config));
        }
        for (i = 0; i < 10; i++)
            bindings[i] = ctrl_button_table[NAT_IDX(config[i], 26)].binding;
    }
}

PPRet pp_thunk_controls_map_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controls_map_apply((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_controls_map_apply = { "controls_map_apply", 0x800D7E88u, "i", 'v', 32, pp_thunk_controls_map_apply, 'g' };
