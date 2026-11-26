/*
 * snd_listeners_update — places the sound listener of each human player.
 *
 * For each of the num_humans player records whose listener is set, calls snd_listener_vectors_set with the listener node and the vectors of the
 * player's car (its position) and view (the default view position and two rows of the view orientation). The record counts of players[] and views[]
 * bound the loop.
 *
 * ROM: 0x800DEC8C (236 bytes)
 */
#include <assert.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_none.h"
#include "audio/snd_listener.h"

void pp_snd_listener_vectors_set(f32 (*node_vectors)[3], const f32 *a, const f32 *b, const f32 *c, const f32 *d);   /* snd_listener_vectors_set.c */

void pp_snd_listeners_update(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        assert(i < (s32)(sizeof players / sizeof players[0]) && i < (s32)(sizeof views / sizeof views[0]));
        if (!snd_listener_is_none(players[i].listener)) {
            ListenerNode *node = snd_listener_node(players[i].listener);
            u8 model = players[i].car_slot;
            assert(model < sizeof cars / sizeof cars[0]);
            pp_snd_listener_vectors_set((f32 (*)[3])&node->a_x, cars[model].RWR, &c_identity[0].pos_x, &views[i].orientation[6],
                                        &views[i].orientation[3]);
        }
    }
}
