/* gamecore/race/rf_sound.c — hand decompilation of the car surface-sound layer update
 * 0x800DFBA0 (ROM 0x800DFBA0..0x800E0047, 1 192 B) and its callee 0x800DFB08 (152 B),
 * docs/082 sec. 1.
 *
 * Both are -O3 group-internal (IPA) functions of the car-sound group:
 *   0x800DFBA0: the car in s0 (the caller 0x800E05F0 sets s0 = s3 = car in the jal delay
 *     slot, for a car with car+0x7CC == 2); it clobbers s0, s1 and f12..f30 without saving
 *     them (the caller does not use them afterwards).
 *   0x800DFB08: the layer state in s0, the level in f12, the style in f28.
 * Here every register input is an explicit parameter.
 *
 * 0x800DFBA0: for each wheel w = 0..3 with surface u16 car+0x61C+2w:
 *   x = (s16 car+0x758 >> 2) as float / 160 (surface 0) or / 80 (surfaces 1, 2, 3); x = |x|
 *   clamped to [0, 1] (the < 0 arm only for -0 / NaN); x = 1 - (1 - x)^2 (skipped when x == 0
 *   for surfaces 1-3); surface 1: x = max(x, f32 car+0x7F8+4w); the n-th wheel on that surface
 *   adds x / (2, 4, 8, 8) to its sum (A: surface 0, B: 1, C: 2 or 3; other surfaces: none).
 *   The largest sum wins (strict tests in the ROM's order: B > A and B > C -> layer 0;
 *   else A < C and B < C -> layer 1; else layer 2): the 3 layers of 0x14 B at
 *   0x801406C0 + slot*0x3C (slot = s16 car+0x7C6). Starting a layer (handle word == -1)
 *   stops the other two (0x80091C04(handle), 0x800D54BC(&layer)) and starts the sound
 *   0x80092360(0xB, slot, 1, 2) (layer 0), or 0x80092360(0x15, slot, 2, 1) when
 *   [0x80124374] < C (result dropped) then 0x80092360(0x14, slot, 1, 2) (layer 1); the
 *   handle is stored. Layer 0 then 0x800DFB08(layer, B * [0x80124370], max'(B, 0.5) - 0.25),
 *   layer 1 0x800DFB08(layer, C, 1.0); layer 2 only stops layers 0 / 1 when its own handle
 *   is -1 (it never starts a sound).
 * 0x800DFB08: level != state+4: store, client_sync 0x80091E5C(handle, level); style !=
 *   state+8: store, then under the audio lock (osRecvMesg(0x80142728, 0, 1) ..
 *   osSendMesg(0x80142728, 0, 0)) 0x80091CA4(handle, -2, -2, -2, style) (IPA a0, f22, f24,
 *   f26, f28); the handle is read after the style store (the jal delay slot).
 * Constants 160, 80, 8, 4, 2, 1, 0.5, 0.25, -2 are lui immediates; [0x80124370] /
 * [0x80124374] are read from the mirror. */
#include "race/raceframe.h"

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
    pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai(pp_ld_u32(l)));
    pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai(l));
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
            pp_st_u32(l, pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai(0xB),
                                   pp_ai((u32)(s32)pp_ld_s16(car + 0x7C6)), pp_ai(1), pp_ai(2)));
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
                pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai(0x15),
                          pp_ai((u32)(s32)pp_ld_s16(car + 0x7C6)), pp_ai(2), pp_ai(1));
            pp_st_u32(l + 0x14, pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai(0x14),
                                          pp_ai((u32)(s32)pp_ld_s16(car + 0x7C6)), pp_ai(1), pp_ai(2)));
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
        pp_call_v(0x80091E5Cu, "if", "client_sync", 2, pp_ai(pp_ld_u32(state)), pp_af(level));
    }
    if (style != RF(state + 8)) {
        pp_st_f32(state + 8, style);
        u32 h = pp_ld_u32(state);
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80091CA4u, "iffff", "entity_transform_calc", 5, pp_ai(h), pp_af(-2.0f), pp_af(-2.0f),
                  pp_af(-2.0f), pp_af(style));
        pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}
