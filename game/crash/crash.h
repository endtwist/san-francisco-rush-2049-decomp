/*
 * crash — declarations for the car crash chain: detection, wreck timer, effect spawner.
 *
 * ROM: 0x800E0B20 (1580 bytes)  crash_detect
 * ROM: 0x800D138C (360 bytes)  crash_wreck_timer
 * ROM: 0x8008EA10 (5544 bytes)  crash_effect_spawn
 */
#ifndef GC_CRASH_H
#define GC_CRASH_H
#include "runtime/pp_rt.h"

typedef struct Car Car;

/* per-car crash detection after the physics step: sets the car's crash flag on a body impact, overspeed or spin (not in game mode 6), or a roof landing */
void crash_detect(Car *car);

/* the wreck timer of player record `index`: the wreck state goes 0 -> 1 when the crash flag is set (camera, explosion request, time stamp)
 * and 1 -> 2 after 2.25 s (game mode 6) or 3.5 s */
void crash_wreck_timer(s32 index);

/* car effect spawner (particles): type 5 is the wreck explosion, 0..4 the per-frame wheel and exhaust effects, 6 and 7 the trails (vec = three offsets) */
void crash_effect_spawn(s32 slot, u32 type, s32 alt, const f32 *vec);
#endif
