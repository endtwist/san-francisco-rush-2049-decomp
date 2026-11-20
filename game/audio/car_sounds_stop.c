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
 * ROM: 0x800D5524 (628 bytes)  car_sounds_stop
 *
 * Native: the car is a Car, the slot's sound set arr_80140420[slot] (definition word, then four layers whose handles and values are the members handle[] and v0[] .. v3[]),
 * the wheel layer arr_80140640[slot], the impact layers layers[slot] (handle[] / v0[] .. v3[]), the ready flags sfx_enable.ready_all[slot]. The reset of a layer is the
 * callee snd_layer_state_init, still called through the registry with the layer's address (the address of its handle member).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_car_sounds_stop(Car *m);

/* the helper of the original (player_conditional_check): release the voice or free the sound of the layer's handle, then reset the layer */
static void layer_stop(const s32 *handle, s32 release)
{
    if (release != 0) {
        voice_release(*handle);
    } else {
        snd_free(*handle);
    }
    snd_layer_state_init(nat_map_n64(handle));
}

/* car_sounds_stop @ 0x800D5524 */
void pp_car_sounds_stop(Car *m)
{
    s32 slot = m->slot_7C6;
    s32 i;

    if (NAT_AT(sfx_enable.ready_all, slot)) {
        arr_80140420_t *set = &NAT_AT(arr_80140420, slot);

        sfx_enable.ready_all[slot] = 0;
        NAT_AT(arr_8010FFCC, slot) = (s8)((slot & 1) == 0);
        for (i = 0; i < 2; i++) {
            if (set->handle[i] != -1) {
                layer_stop(&set->handle[i], m->kind != 2);
            }
        }
        if (set->handle[3] != -1) {
            layer_stop(&set->handle[3], m->kind != 2);
        }
        layer_stop(&NAT_AT(arr_80140640, slot).handle, m->kind != 2);
        if (m->kind == 2) {
            layers_t *impact = &NAT_AT(layers, slot);

            layer_stop(&impact->handle[0], 0);
            layer_stop(&impact->handle[1], 0);
            layer_stop(&impact->handle[2], 0);
            snd_free(NAT_AT(impact_snd_handle, slot));
            NAT_AT(impact_snd_handle, slot) = -1;
            NAT_AT(impact_scrape_state, slot) = 0;
            NAT_AT(impact_state_80140B10, slot).scrape_time = 0.0f;
            snd_free(NAT_AT(arr_801407E0, slot));
            NAT_AT(arr_801407E0, slot) = -1;
            snd_free(NAT_AT(arr_801407C0, slot));
            NAT_AT(arr_801407C0, slot) = -1;
        }
    }
}

PPRet pp_thunk_car_sounds_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_stop((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sounds_stop = { "car_sounds_stop", 0x800D5524u, "i", 'v', 32, pp_thunk_car_sounds_stop, 'g' };
