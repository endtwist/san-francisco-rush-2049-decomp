/*
 * controls_map_apply — loads each local player's control bindings from their saved configuration.
 *
 * For each of the num_humans players it picks a ten-byte configuration row: the default row (default_controls) when `mode` is
 * nonzero, else the row of the player's port in ctrl_config. If the port's changed flag (controls_changed[port]) is set it is
 * cleared and the row is saved with profile_ctrl_config_set to the player's profile (and to the port's default_car entry when there
 * is no profile or `mode` is set). Finally each of the ten bindings of the player record (gas .. btn731) is looked up from its
 * configuration byte in the button table ctrl_button_table.
 *
 * ROM: 0x800D7E88 (496 bytes)
 * dc-direct: profile_ctrl_config_set=save/profile_ctrl_config_set.c
 */
#include <stddef.h>
#include "native/types.h"
#include "native/nat_idx.h"

void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls);   /* save/profile_ctrl_config_set.c: the 11 control bytes */

void pp_controls_map_apply(s32 mode);

_Static_assert(offsetof(PlayerRec, btn731) - offsetof(PlayerRec, gas) == 9 * sizeof(u32), "the ten bindings of a player record are consecutive words");

/* the player's port, the selector of its configuration row */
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
        const s8 *config = mode ? (const s8 *)default_controls : ctrl_config[NAT_IDX(port, 4)].values;
        u32 *bindings = &player->gas;
        if (port != 5 && controls_changed[NAT_IDX(port, 8)] != 0) {
            controls_changed[port] = 0;
            if (player->profile != NULL)
                pp_profile_ctrl_config_set((ProfileRef *)player->profile, (const u8 *)config);
            if (player->profile == NULL || mode)
                pp_profile_ctrl_config_set((ProfileRef *)&default_car[NAT_IDX(port, 4)], (const u8 *)config);
        }
        for (i = 0; i < 10; i++)
            bindings[i] = ctrl_button_table[NAT_IDX(config[i], 26)].binding;
    }
}
