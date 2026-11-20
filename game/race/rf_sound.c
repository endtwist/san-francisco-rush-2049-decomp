/*
 * rf_sound — car surface-sound layers.
 *
 * rf_car_surface_layers(car) sets the three surface-sound layers of a car from its
 * four wheels. Each wheel adds a weight, from the car's speed and the wheel's
 * surface, to layer A (surface 0), B (surface 1) or C (surfaces 2 and 3). The
 * largest sum wins; starting a layer stops the other two. rf_layer_update(state,
 * level, style) sets one layer's level and style, sending each only on change.
 *
 * ROM: 0x800DFBA0 (1192 bytes)  rf_car_surface_layers
 * ROM: 0x800DFB08 (152 bytes)  rf_layer_update
 * Native: rf_car_surface_layers takes the Car; its layers are layers[slot] (three 20-byte layer records), whose addresses go to the registry
 * calls that are not converted (rf_layer_update below, snd_layer_state_init). rf_layer_update is still the mirror port.
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "race/raceframe.h"
#include "rom_calls.h"

#undef rf_car_surface_layers

#define RF(a)  pp_ld_f32(a)

_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "the wheel surface codes are not four consecutive halfwords");
_Static_assert(offsetof(Car, wheel_d) == offsetof(Car, level_vj_level) + 3 * sizeof(f32), "the wheel levels are not four consecutive floats");

/* the surface weight of a wheel from the car's speed (the halfword mph_758_, a quarter of it) */
static f32 surf_x(const Car *car, f32 div, int zero_skip)
{
    f32 x = (f32)(car->mph_758_ >> 2) / div;
    f32 o;

    if (zero_skip && x == 0.0f) return x;
    if (x < 0.0f) x = -x;
    if (x < 0.0f) x = 0.0f;
    else if (1.0f < x) x = 1.0f;
    o = 1.0f - x;
    return 1.0f - o * o;
}

static f32 nth_div(int n) { return n == 1 ? 2.0f : n == 2 ? 4.0f : 8.0f; }

/* stops layer k of the slot's sound state: frees its voice and re-initialises the layer record (a registry call on the record's address) */
static void layer_stop(layers_t *l, s32 k)
{
    snd_free((u32)l->handle[nat_idx(k, 3)]);
    snd_layer_state_init(nat_map_n64(&l->handle[k]));
}

void rf_car_surface_layers(Car *car);

void rf_car_surface_layers(Car *car)
{
    s32 slot = car->slot_7C6;
    layers_t *l;
    int na = 0, nb = 0, nc = 0;
    f32 A = 0.0f, B = 0.0f, C = 0.0f;
    const u16 *surface = &car->sviscode[0];
    const f32 *level = &car->level_vj_level;
    u32 w;

    for (w = 0; w < 4; w++) {
        u16 s = surface[w];

        if (s == 0) {
            f32 x = surf_x(car, 160.0f, 0);
            na++;
            A += x / nth_div(na);
        } else if (s == 1) {
            f32 x;
            f32 pw;

            nb++;
            x = surf_x(car, 80.0f, 1);
            pw = level[w];
            if (x < pw) x = pw;
            B += x / nth_div(nb);
        } else if (s == 2 || s == 3) {
            f32 x;

            nc++;
            x = surf_x(car, 80.0f, 1);
            C += x / nth_div(nc);
        }
    }
    l = &NAT_AT(layers, slot);
    if (A < B && C < B) {
        f32 st;
        f32 lv;

        if (l->handle[0] == -1) {
            layer_stop(l, 1);
            layer_stop(l, 2);
            l->handle[0] = snd_play(0xB, (s32)car->slot_7C6, 1, 2);
        }
        st = 0.5f < B ? B : 0.5f;
        lv = B * unk_80124370;
        rom_rf_layer_update(nat_map_n64(&l->handle[0]), lv, st - 0.25f);
        return;
    }
    if (A < C && B < C) {
        if (l->handle[1] == -1) {
            layer_stop(l, 0);
            layer_stop(l, 2);
            if (unk_80124374 < C)
                snd_play(0x15, (s32)car->slot_7C6, 2, 1);
            l->handle[1] = snd_play(0x14, (s32)car->slot_7C6, 1, 2);
        }
        rom_rf_layer_update(nat_map_n64(&l->handle[1]), C, 1.0f);
        return;
    }
    if (l->handle[2] != -1) return;
    layer_stop(l, 0);
    layer_stop(l, 1);
}

PPRet pp_thunk_rf_car_surface_layers(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    rf_car_surface_layers((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_rf_car_surface_layers = { "rf_car_surface_layers", 0x800DFBA0u, "i", 'v', 32, pp_thunk_rf_car_surface_layers, 'h' };

void rf_layer_update(u32 state, f32 level, f32 style)
{
    PP_FRAME_ROM(fp, 0x20);
    (void)fp;
    if (level != RF(state + 4)) {
        pp_st_f32(state + 4, level);
        snd_volume_set(pp_ld_u32(state), level);
    }
    if (style != RF(state + 8)) {
        pp_st_f32(state + 8, style);
        u32 h = pp_ld_u32(state);
        rom_osRecvMesg(0x80142728u, 0, 1);
        snd_params_set(h, -2.0f, -2.0f, -2.0f, style);
        rom_osSendMesg(0x80142728u, 0, 0);
    }
}
