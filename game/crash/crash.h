/*
 * crash — declarations for the car crash chain: detection, wreck timer, effect spawner.
 *
 * These three functions run on the RDRAM mirror (N64 addresses in, callees through
 * pp_call) and are registered for dispatch by crash10_adapters.c.
 *
 * crash_detect: per-car crash detection after the
 * physics step. Sets the crash byte at car+0x640 on a body impact, overspeed or spin
 * (not in game mode 6), or a roof landing.
 * crash_wreck_timer: the wreck timer of one player
 * record. State rec+0x358 goes 0 -> 1 when the crash byte is set (camera, explosion
 * request rec+0xED = -1, time stamp rec+0x10C) and 1 -> 2 after 2.25 s (mode 6) or 3.5 s.
 * crash_effect_spawn: car particle effect spawner.
 * Type 5 is the wreck explosion, types 0..4 the per-frame wheel and exhaust effects
 * and types 6 and 7 the trails (vec = three offsets).
 *
 * ROM: 0x800E0B20 (1580 bytes)  crash_detect
 * ROM: 0x800D138C (360 bytes)  crash_wreck_timer
 * ROM: 0x8008EA10 (5544 bytes)  crash_effect_spawn
 */
#ifndef GC_CRASH_H
#define GC_CRASH_H
#include "runtime/pp_rt.h"

/* 0x800E0B20 (1580 bytes): per-car crash detection after the physics step (caller
 * 0x800E3724). Sets the crash byte car+0x640 on a body impact, overspeed / spin
 * (not in mode 6) or a roof landing. */
typedef struct Car Car;
void crash_detect(Car *car);   /* native (crash_detect.c) */
/* 0x800D138C (360 bytes): the wreck timer of player record `index` (s16 in a0;
 * caller 0x800E56F8): state rec+0x358 0 -> 1 when the crash byte is set (camera,
 * explosion request rec+0xED = -1, time stamp rec+0x10C), 1 -> 2 after 2.25 s
 * (mode 6) / 3.5 s. */
void crash_wreck_timer(s32 index);
/* 0x8008EA10 (5544 bytes): car effect spawner (particles): type 5 = the wreck explosion
 * (caller 0x80090308), 0..4 per-frame wheel / exhaust effects (0x800B0180), 6 / 7 trails
 * (0x800924F4, vec = 3 offsets). slot s16 in a0. */
void crash_effect_spawn(s32 slot, u32 type, s32 alt, const f32 *vec);   /* native (crash_effect.c) */
#endif
