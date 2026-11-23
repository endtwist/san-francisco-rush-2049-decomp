/*
 * snd_listeners_init — creates a 3D-sound listener for every player.
 *
 * Does nothing if gstate has bit 8 set. Otherwise, for each of the num_humans player records it stores in players[i].listener a listener from
 * snd_listener_add (vectors default_view_pos, default_view_pos, default_view_target and the up vector default_view_up), or "none" when game_mode
 * is 2 and the player's car_slot is nonzero. It then queues the master volume change with options.sfx_volume divided by 10.0 and
 * listener_sfx_amount.
 *
 * snd_listener_add takes the four vectors as float triples (the up vector is assembled from the three model words that hold it) and returns
 * the listener node, which becomes the player's handle (NULL stores the "none" handle).
 *
 * ROM: 0x800D6530 (352 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "snd_listener.h"
ListenerNode *pp_snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3]);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_snd_listeners_init(void);

void pp_snd_listeners_init(void)
{
    s32 i;
    if (!(gstate & 8)) {
        for (i = 0; i < num_humans; i++) {
            if (game_mode != 2 || NAT_AT(players, i).car_slot == 0) {
                const f32 view_position[3] = { default_view_pos.x, default_view_pos.y, default_view_pos.z };
                const f32 view_target[3] = { default_view_target.x, default_view_target.y, default_view_target.z };
                const f32 view_up[3] = { default_view_up_x[0].slot_vj_slot, default_view_up_y[0].slot_vj_slot, default_view_up_z.value };
                ListenerNode *listener = pp_snd_listener_add(view_position, view_position, view_target, view_up);

                players[i].listener = listener != NULL ? listener : snd_listener_none();
            } else {
                players[i].listener = snd_listener_none();
            }
        }
        pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, listener_sfx_amount, 0, 1);
    }
}
