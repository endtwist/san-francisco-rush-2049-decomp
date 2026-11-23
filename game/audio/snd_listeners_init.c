/*
 * snd_listeners_init — creates a 3D-sound listener for every player.
 *
 * Does nothing if debug_flags (gstate) has bit 8 set. Otherwise, for each
 * of the num_humans player records (players[], 76 bytes each),
 * it stores in handle_44 a listener from snd_listener_add (vectors unk_801141B0,
 * unk_801141B0, unk_801141A4 and the triple that starts at arr_80114198), or -1 when game_mode is 2
 * and the record's first byte is nonzero. It then queues the master volume
 * change with the sfx volume divided by 10.0 and the f32 unk_801241AC.
 *
 * ROM: 0x800D6530 (352 bytes)
 * Native: the player records are players[] (the loop bound is checked against its length), the flags word is gstate and the sfx volume
 * options.sfx_volume. snd_listener_add takes the four vectors as float triples (the last one is read from the three words of the model that
 * hold it, which sit in three blocks) and returns the listener node, which is the player's handle (the none value of nat_none.h for no listener).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_none.h"
typedef heap_800C84FC_320 ListenerNode;
ListenerNode *pp_snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3]);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_snd_listeners_init(void);

void pp_snd_listeners_init(void)
{
    s32 i;
    if (!(gstate & 8)) {
        for (i = 0; i < num_humans; i++) {
            if (game_mode != 2 || NAT_AT(players, i).raw_0 == 0) {
                const f32 view_position[3] = { unk_801141B0.x, unk_801141B0.y, unk_801141B0.z };
                const f32 view_target[3] = { unk_801141A4.x, unk_801141A4.y, unk_801141A4.z };
                const f32 view_up[3] = { arr_80114198[0].slot_vj_slot, arr_8011419C[0].slot_vj_slot, unk_801141A0.unk_0_ };
                ListenerNode *listener = pp_snd_listener_add(view_position, view_position, view_target, view_up);

                players[i].handle_44 = listener != NULL ? listener : (ListenerNode *)nat_none_ptr();
            } else {
                players[i].handle_44 = (ListenerNode *)nat_none_ptr();
            }
        }
        pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, unk_801241AC, 0, 1);
    }
}
