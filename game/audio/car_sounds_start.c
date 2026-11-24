/*
 * car_sounds_start — starts a car's engine sounds and resets its other sound layers.
 *
 * Does nothing while sfx_enable is clear or the car is disabled. The car's sound set (car_sound_sets[slot]) takes the definition for the car's
 * category (car_snd_defs). For each of its two engine layers the layer state is reset and, when the definition has a sound object for it, the
 * sound starts: a kind 2 car uses snd_start_cmd, any other car a positioned voice from voice_play_3d. The extra layer, the wheel layer and, for
 * slots below 4, the three impact layers, the impact, horn and bog handles (set to -1) and the impact state (impact_state_reset) are cleared.
 * Finally the slot's sfx_ready flag is set.
 *
 * ROM: 0x800D5E64 (584 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/snd_layer.h"

void pp_impact_state_reset(s16 slot);
u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);

void pp_car_sounds_start(Car *vehicle)
{
    s16 player = vehicle->slot;
    CarSoundSet *set;
    s32 i;
    if (!sfx_enable.enabled || vehicle->enabled)
        return;
    set = &NAT_AT(car_sound_sets, player);
    set->definition = &NAT_AT(car_snd_defs, vehicle->category);
    for (i = 0; i < 2; i++) {
        s32 object;
        snd_layer_reset(snd_layer_engine(set, i));
        object = set->definition->object[i];
        if (object != -1) {
            if (vehicle->kind == 2)
                set->handle[i] = (s32)pp_snd_start_cmd(object, player, 0, 0, 0.0f, 0.0f, 0.0f);
            else
                set->handle[i] = (s32)pp_voice_play_3d((const f32 *)&default_view_pos, 0, 4.0e2f, 0.0f, 1.0f, 0.0f, object,
                                                    player, 0, 128);
        }
    }
    snd_layer_reset(snd_layer_extra(set));
    snd_layer_reset(snd_layer_wheel(&NAT_AT(car_wheel_layers, player)));
    if (player < 4) {
        for (i = 0; i < 3; i++)
            snd_layer_reset(snd_layer_impact(&NAT_AT(layers, player), i));
        NAT_AT(impact_snd_handle, player) = -1;
        pp_impact_state_reset(player);
        NAT_AT(horn_handle, player) = -1;
        NAT_AT(bog_sound_handle, player) = -1;
    }
    NAT_AT(sfx_ready, player) = 1;
}
