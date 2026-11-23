/*
 * car_sounds_stop — stops every sound layer of a car and clears its handles.
 *
 * Only acts if the slot's ready byte (0x8010FFC4) is set; it clears that byte
 * and sets the slot's update toggle (0x8010FFCC) to 1 for even slots. The two
 * engine layers, the fourth record of the sound set (0x80140420 + slot*84) and
 * the wheel layer (0x80140640) are stopped if they hold a handle, with
 * voice_release for positioned voices or snd_free for sound mode 2 (+1996), and
 * reset by snd_layer_state_init. For mode 2 cars it also frees the three
 * layers at 0x801406C0 and the handles at 0x80140AE0, 0x801407E0 and 0x801407C0
 * (each set to -1), and clears the halfword 0x80140A08 and the float 0x80140B10
 * of that slot.
 *
 * The static helper (ROM 0x800D54E0) does the stop and reset of one layer.
 *
 * Native: the car is a Car, the sound set an element of car_sound_sets (its layer states are two `handle` / `level` / .. pairs and the fourth
 * record `extra_*`), the wheel layer an element of car_wheel_layers, the three impact layers one element of `layers`. The tables are indexed through
 * NAT_AT: a slot outside a table is a fault (the original ran into the next global; the mode 2 tables hold the four local players). The
 * callees are native functions called directly; a layer state is handed over as the references to its five members (audio/snd_layer.h).
 *
 * ROM: 0x800D5524 (628 bytes)  car_sounds_stop
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/snd_layer.h"
void pp_snd_free(s32 h);
void pp_voice_release(s32 h);

void pp_car_sounds_stop(Car *car);

/* Stops one layer: a positioned voice is released, a sound mode 2 sound is freed; the layer state is reset. */
static void layer_stop(s32 handle, SndLayerRef state, s32 positioned)
{
    if (positioned != 0)
        pp_voice_release(handle);
    else
        pp_snd_free(handle);
    snd_layer_reset(state);
}

void pp_car_sounds_stop(Car *car)
{
    s32 slot = car->slot;
    s32 positioned;
    CarSoundSet *set;
    layers_t *impact;
    s32 i;

    if (!NAT_AT(sfx_ready, slot))
        return;
    NAT_AT(sfx_ready, slot) = 0;
    NAT_AT(car_sound_skip_next, slot) = (s8)((slot & 1) == 0);
    set = &NAT_AT(car_sound_sets, slot);
    positioned = car->kind != 2;
    for (i = 0; i < 2; i++) {
        if (set->handle[i] != -1)
            layer_stop(set->handle[i], snd_layer_engine(set, i), positioned);
    }
    if (set->extra_handle != -1)
        layer_stop(set->extra_handle, snd_layer_extra(set), positioned);
    layer_stop(NAT_AT(car_wheel_layers, slot).handle, snd_layer_wheel(&NAT_AT(car_wheel_layers, slot)), positioned);
    if (car->kind == 2) {
        impact = &NAT_AT(layers, slot);
        for (i = 0; i < 3; i++)
            layer_stop(impact->handle[i], snd_layer_impact(impact, i), 0);
        pp_snd_free(NAT_AT(impact_snd_handle, slot));
        NAT_AT(impact_snd_handle, slot) = -1;
        NAT_AT(impact_scrape_state, slot) = 0;
        NAT_AT(impact_scrape_timers, slot).scrape_time = 0.0f;
        pp_snd_free(NAT_AT(horn_handle, slot));
        NAT_AT(horn_handle, slot) = -1;
        pp_snd_free(NAT_AT(bog_sound_handle, slot));
        NAT_AT(bog_sound_handle, slot) = -1;
    }
}

PPRet pp_thunk_car_sounds_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_stop((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sounds_stop = { "car_sounds_stop", 0x800D5524u, "i", 'v', 32, pp_thunk_car_sounds_stop, 'g' };
