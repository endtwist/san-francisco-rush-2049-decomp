/* game/race/raceframe.h -- race-frame ports of the raceframe lane (car surface sounds and the per-car ground quad).
 * The functions take the native records (Car, layers_t, CarSlot). */
#ifndef GAMECORE_RACEFRAME_H
#define GAMECORE_RACEFRAME_H
#include "runtime/pp_rt.h"
#include "native/types.h"

/* anim_object_update / att_pos / att_rot (animated level-object task and its path steps): one port,
 * frontend/fe10_attract.c (anim_object_update / att_pos / att_rot). */

/* rf_car_surface_layers car surface-sound layers (called by car_sound_update for a car with kind 2). */
/* native (rf_sound.c): void rf_car_surface_layers(Car *car) */
/* rf_layer_update sound-layer level / style update : layer k of the sound state `layers` takes the level and the style, each sent only when it changes. */
void rf_layer_update(layers_t *layers, s32 k, f32 level, f32 style);

/* rf_car_quad per-car ground quad (a0 = the car's slot record, a1 unused; called through the
 * physics object list as fn(slot, 1)). Decomp label "entity_render_setup". */
void rf_car_quad(CarSlot *task, s32 a1);
#endif
