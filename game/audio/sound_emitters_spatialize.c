/*
 * sound_emitters_spatialize — updates gain and pans of the positioned sound emitters against every listener.
 *
 * Under the sound command lock it walks the emitter list voice_entity_active_list. An emitter whose sound is in state 2 with no pending commands,
 * not looped and no longer has an active voice is released with snd_node_free. Emitters whose sound is not paused are updated: for each
 * listener (list snd_listener_list: position, two basis vectors) the direction to the emitter is normalised and projected on the listener's
 * right (cross of the two basis vectors) and forward axes. The listener's gain is the emitter's near gain falling linearly to its far gain over
 * its range (never below 0), and the listener contributions are weighted by gain. The summed gain is clamped to 0..1 and the two pans to -1..1
 * and sent with snd_params_set.
 *
 * ROM: 0x80098AE4 (1236 bytes)
 *
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/host.h"
#include "native/array_bounds.h"
#include <string.h>
s32 voice_is_active(s32 id);

SndNode *snd_handle_lookup(s32 h);
void snd_node_free(SndNode *effect);
void snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
f32 race_vec_normalize(f32 v[3]);
/* The emitter list is voice_entity_active_list (VoiceEntity: position, range `volume`, near and far gain, the sound handle `tag`), the listener
 * list snd_listener_list (ListenerNode: position a_*, the two basis vectors c_* and d_*); per listener the gain, the side pan and the front pan
 * are kept in three local arrays. */
void sound_emitters_spatialize(void)
{
    const f32 zero = 0.0f, one = 1.0f;
    VoiceEntity *emitter;
    snd_mutex_take();
    emitter = voice_entity_active_list.head;
    while (emitter != NULL) {
        VoiceEntity *next = emitter->next;
        SndNode *node = snd_handle_lookup(emitter->tag);
        if (node->state_s32 == 2 && node->msg_count == 0 && node->looped == 0 && voice_is_active(node->voice_link) == 0) {
            snd_node_free(node);
            emitter = next;
            continue;
        }
        if (node->paused_s8 != 0) {
            emitter = next;
            continue;
        }
        {
            f32 f20 = zero, f22 = zero, f24 = zero, gain, pan1, pan2;
            f32 f28 = emitter->f36;
            /* the original keeps the three arrays 5 floats apart in its frame (gains at +0, front at +5, side at +10), so a listener count over 5 runs one
             * array into the next: one run of floats holds them */
            f32 slots[28];
            f32 d[3];
            s32 i, n, k = 0;
            ListenerNode *l;
            memset(slots, 0, sizeof slots);
            for (l = snd_listener_list.head; l != NULL; l = l->next, k++) {
                f32 dist, m0x, m0y, m0z, m1x, m1y, m1z, cx, cy, cz, dx, dy, dz, P, R, f14, f2, f0;
                d[0] = emitter->x - l->a_x;
                d[1] = emitter->y - l->a_y;
                d[2] = emitter->z - l->a_z;
                dist = race_vec_normalize(d);
                m0x = l->c_x; m0y = l->c_y; m0z = l->c_z;
                m1x = l->d_x; m1y = l->d_y; m1z = l->d_z;
                cx = m1y * m0z - m0y * m1z;
                cy = m1z * m0x - m0z * m1x;
                cz = m1x * m0y - m0x * m1y;
                dx = d[0]; dy = d[1]; dz = d[2];
                P = dz * cz + (cx * dx + cy * dy);
                R = dz * m0z + (m0x * dx + m0y * dy);
                ARRAY_AT(slots, 10 + k) = P;
                ARRAY_AT(slots, 5 + k) = R;
                f14 = emitter->volume;
                if (zero < f14) {
                    f32 f4 = dist / f14;
                    f32 f12 = emitter->gain_near;
                    ARRAY_AT(slots, k) = f12 - (f12 - emitter->gain_far) * f4;
                    f2 = ARRAY_AT(slots, k);
                    if (f2 < zero) {
                        ARRAY_AT(slots, k) = zero;
                        f2 = ARRAY_AT(slots, k);
                    }
                } else {
                    ARRAY_AT(slots, k) = emitter->gain_near;
                    f2 = ARRAY_AT(slots, k);
                }
                f0 = slots[10 + k];
                f20 = f20 + f2;
                slots[10 + k] = f0 - f0 * f2;
            }
            if (f20 < zero)
                gain = zero;
            else
                gain = one < f20 ? one : f20;
            n = snd_listener_list.count;
            for (i = 0; i < n; i++) {
                f32 f0;
                if (f20 == zero)
                    continue;
                f0 = ARRAY_AT(slots, i) / f20;
                f22 = f22 + slots[10 + i] * f0;
                f24 = f24 + slots[5 + i] * f0;
            }
            if (f22 < -one)
                pan1 = -one;
            else
                pan1 = one < f22 ? one : f22;
            if (f24 < -one)
                pan2 = -one;
            else
                pan2 = one < f24 ? one : f24;
            snd_params_set(emitter->tag, gain, pan1, pan2, f28);
        }
        emitter = next;
    }
    snd_mutex_give();
}
