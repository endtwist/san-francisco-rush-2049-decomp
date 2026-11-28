/*
 * snd_listeners_update — places the sound listener of each human player.
 *
 * For each of the num_humans player records whose listener is set, calls snd_listener_vectors_set with the listener node and the vectors of the
 * player's car (its position) and view (the default view position and two rows of the view orientation). The record counts of players[] and views[]
 * bound the loop.
 *
 * ROM: 0x800DEC8C (236 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_none.h"
#include "audio/snd_listener.h"
#include "native/nat_bounds.h"

void pp_snd_listener_vectors_set(f32 (*node_vectors)[3], const f32 *a, const f32 *b, const f32 *c, const f32 *d);   /* snd_listener_vectors_set.c */

void pp_snd_listeners_update(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        if (!snd_listener_is_none(NAT_AT(players, i).listener)) {
            ListenerNode *node = NAT_AT(players, i).listener;
            u8 model = NAT_AT(players, i).car_slot;
            pp_snd_listener_vectors_set((f32 (*)[3])&node->a_x, NAT_AT(cars, model).RWR, &c_identity[0].pos_x, &NAT_AT(views, i).orientation[6],
                                        &NAT_AT(views, i).orientation[3]);
        }
    }
}
