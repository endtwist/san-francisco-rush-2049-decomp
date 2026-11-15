/* gamecore/race/raceframe.h — race-frame hand ports of the raceframe lane (docs/082).
 * Every function runs on the RDRAM mirror (pp_rt); callees go through pp_call (hand port >
 * registry > validation ROM fallback / production loud stub). Implicit (IPA) register inputs
 * of the ROM are explicit parameters here; the register each one comes from is noted. */
#ifndef GAMECORE_RACEFRAME_H
#define GAMECORE_RACEFRAME_H
#include "ported/rt/pp_rt.h"

/* 0x800C0AC0 / 0x800C04CC / 0x800C00E0 (animated level-object task and its path steps): one port,
 * frontend/fe10_attract.c (fe_attract_anim / att_pos / att_rot), registered via hand/fe10_adapters.c. */

/* 0x800DFBA0 car surface-sound layers (IPA: car in s0; called by 0x800E05F0 for a
 * car with car+0x7CC == 2). */
void rf_car_surface_layers(u32 car);
/* 0x800DFB08 sound-layer level / style update (IPA: layer state in s0, level in f12,
 * style in f28). */
void rf_layer_update(u32 state, f32 level, f32 style);

/* 0x8008C884 per-car ground quad (a0 = task record, a1 unused; called through the
 * physics object list as fn(task, 1)). Decomp label "entity_render_setup". */
void rf_car_quad(u32 task, u32 a1);
#endif
