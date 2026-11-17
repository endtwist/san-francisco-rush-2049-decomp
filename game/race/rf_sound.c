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
 */
#include "race/raceframe.h"
#include "rom_calls.h"

#define RF(a)  pp_ld_f32(a)
#define LAYERS 0x801406C0u

static f32 surf_x(u32 car, f32 div, int zero_skip)
{
    f32 x = (f32)(pp_ld_s16(car + 0x758) >> 2) / div;
    if (zero_skip && x == 0.0f) return x;
    if (x < 0.0f) x = -x;
    if (x < 0.0f) x = 0.0f;
    else if (1.0f < x) x = 1.0f;
    f32 o = 1.0f - x;
    return 1.0f - o * o;
}

static f32 nth_div(int n) { return n == 1 ? 2.0f : n == 2 ? 4.0f : 8.0f; }

static void layer_stop(u32 l)
{
    snd_free(pp_ld_u32(l));
    snd_layer_state_init(l);
}

void rf_car_surface_layers(u32 car)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    s32 slot = pp_ld_s16(car + 0x7C6);
    int na = 0, nb = 0, nc = 0;
    f32 A = 0.0f, B = 0.0f, C = 0.0f;
    for (u32 w = 0; w < 4; w++) {
        u16 s = pp_ld_u16(car + 0x61C + 2 * w);
        if (s == 0) {
            f32 x = surf_x(car, 160.0f, 0);
            na++;
            A += x / nth_div(na);
        } else if (s == 1) {
            nb++;
            f32 x = surf_x(car, 80.0f, 1);
            f32 pw = RF(car + 0x7F8 + 4 * w);
            if (x < pw) x = pw;
            B += x / nth_div(nb);
        } else if (s == 2 || s == 3) {
            nc++;
            f32 x = surf_x(car, 80.0f, 1);
            C += x / nth_div(nc);
        }
    }
    u32 l = LAYERS + (u32)slot * 0x3Cu;
    if (A < B && C < B) {
        if (pp_ld_s32(l) == -1) {
            layer_stop(l + 0x14);
            layer_stop(l + 0x28);
            pp_st_u32(l, snd_play(0xB, (s32)pp_ld_s16(car + 0x7C6), 1, 2));
        }
        f32 st = 0.5f < B ? B : 0.5f;
        f32 lv = B * RF(0x80124370u);
        pp_call_v(0x800DFB08u, "iff", "mode_select_input", 3, pp_ai(l), pp_af(lv), pp_af(st - 0.25f));
        return;
    }
    if (A < C && B < C) {
        if (pp_ld_s32(l + 0x14) == -1) {
            layer_stop(l);
            layer_stop(l + 0x28);
            if (RF(0x80124374u) < C)
                snd_play(0x15, (s32)pp_ld_s16(car + 0x7C6), 2, 1);
            pp_st_u32(l + 0x14, snd_play(0x14, (s32)pp_ld_s16(car + 0x7C6), 1, 2));
        }
        pp_call_v(0x800DFB08u, "iff", "mode_select_input", 3, pp_ai(l + 0x14), pp_af(C), pp_af(1.0f));
        return;
    }
    if (pp_ld_s32(l + 0x28) != -1) return;
    layer_stop(l);
    layer_stop(l + 0x14);
}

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
        pp_call_v(0x80091CA4u, "iffff", "snd_params_set", 5, pp_ai(h), pp_af(-2.0f), pp_af(-2.0f),
                  pp_af(-2.0f), pp_af(style));
        rom_osSendMesg(0x80142728u, 0, 0);
    }
}
