/*
 * snd_listeners_init — creates a 3D-sound listener for every player.
 *
 * Does nothing if gstate has bit 8 set. Otherwise, for each of the num_humans player records it stores in players[i].listener a listener from
 * snd_listener_add (the vectors the original reads out of the identity transform c_identity: its zero position twice, its third row (0, 0, 1)
 * as the target and its second row (0, 1, 0) as the up vector), or "none" when game_mode
 * is 2 and the player's car_slot is nonzero. It then queues the master volume change with options.sfx_volume divided by 10.0 and
 * listener_sfx_amount.
 *
 * snd_listener_add takes the four vectors as float triples and returns
 * the listener node, which becomes the player's handle (NULL stores the "none" handle).
 *
 * ROM: 0x800D6530 (352 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "snd_listener.h"
ListenerNode *snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3]);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void snd_listeners_init(void)
{
    s32 i;
    if (!(gstate & 8)) {
        for (i = 0; i < num_humans; i++) {
            if (game_mode != 2 || ARRAY_AT(players, i).car_slot == 0) {
                const f32 view_position[3] = { c_identity[0].pos_x, c_identity[0].pos_y, c_identity[0].pos_z };
                const f32 view_target[3] = { c_identity[0].m[6], c_identity[0].m[7], c_identity[0].m[8] };
                const f32 view_up[3] = { c_identity[0].m[3], c_identity[0].m[4], c_identity[0].m[5] };
                ListenerNode *listener = snd_listener_add(view_position, view_position, view_target, view_up);

                ARRAY_AT(players, i).listener = listener != NULL ? listener : snd_listener_none();
            } else {
                ARRAY_AT(players, i).listener = snd_listener_none();
            }
        }
        pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, listener_sfx_amount, 0, 1);
    }
}
