/*
 * snd_listeners_init — creates a 3D-sound listener for every player.
 *
 * Does nothing if debug_flags (gstate) has bit 8 set. Otherwise, for each
 * of the num_humans player records (players[], 76 bytes each),
 * it stores in handle_44 a listener from snd_listener_add (vectors default_view_pos,
 * default_view_pos, default_view_target and the triple that starts at default_view_up_x), or -1 when game_mode is 2
 * and the record's first byte is nonzero. It then queues the master volume
 * change with the sfx volume divided by 10.0 and the f32 listener_sfx_amount.
 *
 * ROM: 0x800D6530 (352 bytes)
 * Native: the player records are players[] (the loop bound is checked against its length), the flags word is gstate and the sfx volume
 * options.sfx_volume. snd_listener_add takes the four vectors as float triples (the last one is read from the three words of the model that
 * hold it, which sit in three blocks) and returns the listener node, which is the player's handle (NULL, no node, stores the "none" handle).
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
