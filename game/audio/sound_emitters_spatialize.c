/*
 * sound_emitters_spatialize — updates gain and pans of the positioned sound emitters
 * against every listener.
 *
 * Under the audio lock (0x80142728) it walks the emitter list at *0x801461F0.
 * An emitter whose sound entity is kind 2 and no longer has an active voice is
 * released with snd_node_free. Emitters whose sound entity has its
 * +0x18 flag clear are updated: for each listener (list *0x80146190, position at
 * +0xC, two basis vectors at +0x24 and +0x30) the direction to the emitter is
 * normalised and projected on the listener's right (cross of the two basis
 * vectors) and forward axes. The listener's gain is the emitter's near gain
 * falling linearly to its far gain over its range (never below 0), and the
 * listener contributions are weighted by gain. The summed gain is clamped to
 * 0..1 and the two pans to -1..1 and sent with snd_params_set.
 *
 * ROM: 0x80098AE4 (1236 bytes)
 *
 * dc-direct: 0x80098A54=race/race.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
s32 pp_voice_is_active(s32 id);
#undef vec3_normalize_safe    /* rom_calls.h: the registry call; race_vec_normalize is called directly */
#undef snd_handle_lookup      /* the native functions are called directly */
#undef snd_node_free
#undef snd_params_set

heap_800992AC_5440 *pp_snd_handle_lookup(s32 h);
void pp_snd_node_free(heap_800992AC_5440 *effect);
void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
f32 race_vec_normalize(f32 v[3]);
void pp_sound_emitters_spatialize(void);

static heap_800C84FC_2816 *entity_obj(u32 n64)
{
    return n64 ? (heap_800C84FC_2816 *)nat_obj_at(NAT_SID_heap_800C84FC_2816, n64) : NULL;
}

static heap_800C84FC_320 *listener_obj(u32 n64)
{
    return n64 ? (heap_800C84FC_320 *)nat_obj_at(NAT_SID_heap_800C84FC_320, n64) : NULL;
}

/* sound_emitters_spatialize @ 0x80098AE4. The emitter list is voice_entity_active_list (records heap_800C84FC_2816: position x_c / y_10 / z, range
 * `volume`, near and far gain x_1c / y_20, the sound handle `tag`), the listener list snd_listener_list (heap_800C84FC_320: position a_*, the two
 * basis vectors c_* and d_*); per listener the original kept three float arrays in its frame (gain at +0xC0, side pan at +0xE8, front pan at
 * +0xD4), here three local arrays. */
void pp_sound_emitters_spatialize(void)
{
    const f32 zero = 0.0f, one = 1.0f;
    heap_800C84FC_2816 *emitter;
    nat_snd_lock_take();
    emitter = entity_obj(voice_entity_active_list.head);
    while (emitter != NULL) {
        heap_800C84FC_2816 *next = emitter->next;
        heap_800992AC_5440 *node = pp_snd_handle_lookup(emitter->tag);
        if (node->state_s32 == 2 && node->msg_count == 0 && node->looped == 0 && pp_voice_is_active(node->voice_link) == 0) {
            pp_snd_node_free(node);
            emitter = next;
            continue;
        }
        if (node->unk_18_s8 != 0) {
            emitter = next;
            continue;
        }
        {
            f32 f20 = zero, f22 = zero, f24 = zero, gain, pan1, pan2;
            f32 f28 = emitter->f36;
            f32 gains[8], side[8], front[8];
            f32 d[3];
            s32 i, n, k = 0;
            heap_800C84FC_320 *l;
            memset(gains, 0, sizeof gains);
            memset(side, 0, sizeof side);
            memset(front, 0, sizeof front);
            for (l = listener_obj(snd_listener_list.head); l != NULL; l = l->next, k++) {
                f32 dist, m0x, m0y, m0z, m1x, m1y, m1z, cx, cy, cz, dx, dy, dz, P, R, f14, f2, f0;
                d[0] = emitter->x_c - l->a_x;
                d[1] = emitter->y_10 - l->a_y;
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
                NAT_AT(side, k) = P;
                NAT_AT(front, k) = R;
                f14 = emitter->volume;
                if (zero < f14) {
                    f32 f4 = dist / f14;
                    f32 f12 = emitter->x_1c;
                    NAT_AT(gains, k) = f12 - (f12 - emitter->y_20) * f4;
                    f2 = gains[k];
                    if (f2 < zero) {
                        gains[k] = zero;
                        f2 = gains[k];
                    }
                } else {
                    NAT_AT(gains, k) = emitter->x_1c;
                    f2 = gains[k];
                }
                f0 = side[k];
                f20 = f20 + f2;
                side[k] = f0 - f0 * f2;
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
                f0 = NAT_AT(gains, i) / f20;
                f22 = f22 + side[i] * f0;
                f24 = f24 + front[i] * f0;
            }
            if (f22 < -one)
                pan1 = -one;
            else
                pan1 = one < f22 ? one : f22;
            if (f24 < -one)
                pan2 = -one;
            else
                pan2 = one < f24 ? one : f24;
            pp_snd_params_set(emitter->tag, gain, pan1, pan2, f28);
        }
        emitter = next;
    }
    nat_snd_lock_give();
}

PPRet pp_thunk_sound_emitters_spatialize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_emitters_spatialize();
    return r;
}
const PPPortInfo pp_info_sound_emitters_spatialize = { "sound_emitters_spatialize", 0x80098AE4u, "", 'v', 32, pp_thunk_sound_emitters_spatialize, 'o' };
