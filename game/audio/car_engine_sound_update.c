/*
 * car_engine_sound_update — sets volume and pitch of a car's engine sound
 * layers from its engine speed and load.
 *
 * Does nothing while the sound enable flag (sfx_enable) is clear. rpm is the absolute
 * value of the car's engine speed (+2000), floored at 890 when bit 0x400000 of
 * gstate is clear and the car's sound mode (+1996) is not 2; load is the
 * float at +1028. Each of the two engine layers of the car's sound set
 * (the sound set of the car's slot, 84 bytes) gets a volume (from the ratio of two rpm references,
 * clamped to 0..2) and a pitch interpolated over three rpm breakpoints and
 * scaled by the load. Mode 2 cars scale the pitch by 0.8 - 0.05 per player and
 * send a changed value to the layer's sound handle. Other cars scale it by 0.75
 * and update their positioned voices with voice_position_set; there, when the
 * race countdown halfword is positive, a random extra voice (sound 98..100, one
 * try in five) starts on the fourth record while it is not playing, and with
 * bit 0x400000 set that record is released instead. Returns early if a layer
 * has no handle.
 *
 * ROM: 0x800E0050 (1440 bytes)
 *
 * Native: the car is a Car record, its sound set an element of the sound-set table (definition pointer, the two layer states, the extra layer state),
 * the definition a CarSndDef whose layer records hold the tuning. Each layer state caches the last pitch (level) and volume (style) that was
 * sent. The positions given to voice_position_set are address-map addresses of the car's position and of the identity vector. Audit row
 * B00029 (rng-coupled-to-audio-state): the draws stay on the game RNG through rand_float_max, in the original's order and under the same
 * voice_is_playing condition; the call sequence is part of the behaviour.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/snd_layer.h"
#include "rom_calls.h"
void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_snd_volume_set(s32 h, f32 opacity);
void pp_player_conditional_check(SndLayerRef layer, s32 arg1);
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b);
f32 pp_rand_float_max(f32 max);
s32 pp_voice_is_playing(s32 h);

#define GSTATE_RACE_RUNNING 0x400000u

static void pp_eng_volume(s32 handle, f32 value);
void pp_car_engine_sound_update(Car *vehicle);

/* Sets the volume of a sound handle under the sound command lock. */
static void pp_eng_volume(s32 handle, f32 value)
{
    nat_lock_take(NAT_LOCK_SOUND);
    pp_snd_params_set(handle, -2.0f, -2.0f, -2.0f, value);
    nat_lock_give(NAT_LOCK_SOUND);
}

void pp_car_engine_sound_update(Car *vehicle)
{
    f32 rpm;
    f32 load;
    s32 player = vehicle->slot;
    CarSoundSet *set;
    s32 i;

    if (sfx_enable.enabled == 0)
        return;
    if (vehicle->rpm < 0)
        rpm = (f32)-vehicle->rpm;
    else
        rpm = (f32)vehicle->rpm;
    load = vehicle->engtorque;
    if (!(gstate & GSTATE_RACE_RUNNING) && vehicle->kind != 2 && !(rpm < 8.9e2f))
        rpm = 8.9e2f;
    set = &NAT_AT(car_sound_sets, player);
    for (i = 0; i < 2; i++) {
        const CarSndDef *def;
        f32 vol;
        f32 pitch;

        if (set->handle[i] == -1)
            return;
        def = set->definition;
        vol = ((f32)def->rpm_ref0[i] / (f32)def->rpm_ref1[i]) * (rpm / (f32)(s32)def->rpm_ref0[i] - 1.0f) + 1.0f;
        vol = vol < 0.0f ? 0.0f : (vol > 2.0f ? 2.0f : vol);
        if (rpm < (f32)(s32)def->bp0[i]) {
            pitch = def->pitch0[i];
        } else if (rpm < (f32)(s32)def->bp1[i]) {
            pitch = (rpm - (f32)(s32)def->bp0[i]) / (f32)(def->bp1[i] - def->bp0[i]);
            pitch = (def->pitch1[i] - def->pitch0[i]) * pitch + def->pitch0[i];
        } else if (rpm < (f32)(s32)def->bp2[i]) {
            pitch = (rpm - (f32)(s32)def->bp1[i]) / (f32)(def->bp2[i] - def->bp1[i]);
            pitch = (def->pitch2[i] - def->pitch1[i]) * pitch + def->pitch1[i];
        } else {
            pitch = def->pitch2[i];
        }
        pitch = pitch * (0.85f + ((load + 2.0e2f) / 9.0e2f) * 0.15f);
        if (vehicle->kind == 2) {
            pitch = pitch * (0.8f - 0.05f * (f32)(game_mode == 2 ? 1 : (s32)num_humans));
            if (vol != set->style[i]) {
                set->style[i] = vol;
                pp_eng_volume(set->handle[i], vol);
            }
            if (pitch != set->level[i]) {
                set->level[i] = pitch;
                pp_snd_volume_set(set->handle[i], pitch);
            }
        } else {
            pitch = pitch * 0.75f;
            if (gstate & GSTATE_RACE_RUNNING) {
                if (set->extra_handle != -1)
                    pp_player_conditional_check(snd_layer_extra(set), 1);
            } else if (0.75f < (f32)(s32)countdown_value) {
                if (set->extra_handle == -1 || pp_voice_is_playing(set->extra_handle) == 0) {
                    if (pp_f2i_s32(pp_rand_float_max(5.0f)) == 0) {
                        set->extra_handle = (s32)pp_voice_play_3d((const f32 *)&default_view_pos, 0, 4.0e2f, 0.0f, 1.0f, 0.0f,
                                                               pp_f2i_s32(pp_rand_float_max(3.0f) + 98.0f), player, 0, 128);
                        pp_voice_position_set(set->extra_handle, vehicle->RWR, 0, 0.8f, -2.0f);
                    }
                }
            }
            if (vol != set->style[i])
                set->style[i] = vol;
            else
                vol = -2.0f;
            pp_voice_position_set(set->handle[i], vehicle->RWR, 0, pitch, vol);
        }
    }
}

PPRet pp_thunk_car_engine_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_engine_sound_update((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_engine_sound_update = { "car_engine_sound_update", 0x800E0050u, "i", 'v', 32, pp_thunk_car_engine_sound_update, 'g' };
