/*
 * snd_listeners_update — places the node of each player with one.
 *
 * For each of the num_humans (0x8014A108) player records (0x8014A118, 76 bytes) whose node (+0x44) is not the "none" handle, calls snd_listener_vectors_set with the node and the vectors of the player's car model
 * (0x8014A250 + 0x808 * model).
 *
 * ROM: 0x800DEC8C (236 bytes)
 * Native: the player records, the car records and the view records are players[], cars[] and views[] of native/types.h; the vectors go to the callee (still a registry call)
 * as their N64 addresses from the address map. The record count of players[] in the model is 2: the loop bound is checked against it.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "audio/snd_listener.h"

void pp_snd_listeners_update(void);
void pp_snd_listener_vectors_set(f32 (*node_vectors)[3], const f32 *a, const f32 *b, const f32 *c, const f32 *d);   /* snd_listener_vectors_set.c */

#include <assert.h>

void pp_snd_listeners_update(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        assert(i < (s32)(sizeof players / sizeof players[0]) && i < (s32)(sizeof views / sizeof views[0]));
        if (!snd_listener_is_none(players[i].handle_44)) {
            ListenerNode *node = snd_listener_node(players[i].handle_44);
            u8 model = players[i].raw_0;
            assert(model < sizeof cars / sizeof cars[0]);
            pp_snd_listener_vectors_set((f32 (*)[3])&node->a_x, cars[model].RWR, &unk_801141B0.x, &views[i].rot_0[6],
                                        &views[i].rot_0[3]);
        }
    }
}

PPRet pp_thunk_snd_listeners_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_update();
    return r;
}
const PPPortInfo pp_info_snd_listeners_update = { "snd_listeners_update", 0x800DEC8Cu, "", 'v', 32, pp_thunk_snd_listeners_update, 'g' };
