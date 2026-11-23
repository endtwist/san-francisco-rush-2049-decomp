/*
 * car_sounds_start — starts a car's engine sounds and resets its other sound
 * layers.
 *
 * Does nothing while the sound flag 0x8010FFC0 is clear or the car is disabled
 * (+1600). The car's sound set (0x80140420 + slot*84) takes the definition for
 * the car's category (0x8010FD80 + category*64). For each of its two engine
 * layers the layer state is reset and, when the definition has a sound object
 * for it, the sound starts: sound mode 2 (+1996) uses snd_start_cmd, any other
 * mode a positioned voice from voice_play_3d. The extra record, the wheel layer
 * (0x80140640) and, for slots below 4, the three layers at 0x801406C0, the
 * impact handles (0x80140AE0, 0x801407E0, 0x801407C0, set to -1) and the
 * impact state (impact_state_reset) are cleared. Finally the slot's ready byte
 * (0x8010FFC4) is set.
 *
 * ROM: 0x800D5E64 (584 bytes)
 *
 * Native: the car is a Car record, the sound set an element of car_sound_sets (definition pointer, two layer states, the extra layer state),
 * the definition a CarSndDef. The layer states are reset by snd_layer_state_init, which takes the N64 address of a state.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/snd_layer.h"

void pp_car_sounds_start(Car *vehicle);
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

PPRet pp_thunk_car_sounds_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_start((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sounds_start = { "car_sounds_start", 0x800D5E64u, "i", 'v', 32, pp_thunk_car_sounds_start, 'g' };
