/* game/race/raceframe.h -- race-frame ports of the raceframe lane (car surface sounds and the per-car ground quad).
 * The functions take the native records (Car, layers_t, CarSlot); the registry entries of raceframe_adapters.c map the
 * N64 addresses a ROM caller passes. Implicit (IPA) register inputs of the ROM are explicit parameters here. */
#ifndef GAMECORE_RACEFRAME_H
#define GAMECORE_RACEFRAME_H
#include "runtime/pp_rt.h"
#include "native/types.h"

/* 0x800C0AC0 / 0x800C04CC / 0x800C00E0 (animated level-object task and its path steps): one port,
 * frontend/fe10_attract.c (anim_object_update / att_pos / att_rot), registered via hand/fe10_adapters.c. */

/* 0x800DFBA0 car surface-sound layers (IPA: car in s0; called by 0x800E05F0 for a
 * car with car+0x7CC == 2). */
/* native (rf_sound.c): void rf_car_surface_layers(Car *car) */
/* 0x800DFB08 sound-layer level / style update (IPA: layer state in s0, level in f12,
 * style in f28): layer k of the sound state `layers` takes the level and the style, each sent only when it changes. */
void rf_layer_update(layers_t *layers, s32 k, f32 level, f32 style);

/* 0x8008C884 per-car ground quad (a0 = the car's slot record, a1 unused; called through the
 * physics object list as fn(slot, 1)). Decomp label "entity_render_setup". */
void rf_car_quad(CarSlot *task, s32 a1);
#endif
