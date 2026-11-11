/* gamecore/crash/crash.h — the wreck chain hand ports (docs/078): crash detection,
 * the wreck timer and the explosion effect, on the RDRAM mirror (N64 addresses in,
 * callees through pp_call). Registered by gamecore/ported/hand/crash10_adapters.c. */
#ifndef GC_CRASH_H
#define GC_CRASH_H
#include "ported/rt/pp_rt.h"

/* 0x800E0B20 (1580 bytes): per-car crash detection after the physics step (caller
 * 0x800E3724). Sets the crash byte car+0x640 on a body impact, overspeed / spin
 * (not in mode 6) or a roof landing. */
void crash_detect(u32 car);
/* 0x800D138C (360 bytes): the wreck timer of player record `index` (s16 in a0;
 * caller 0x800E56F8): state rec+0x358 0 -> 1 when the crash byte is set (camera,
 * explosion request rec+0xED = -1, time stamp rec+0x10C), 1 -> 2 after 2.25 s
 * (mode 6) / 3.5 s. */
void crash_wreck_timer(s32 index);
/* 0x8008EA10 (5544 bytes): car effect spawner (particles): type 5 = the wreck explosion
 * (caller 0x80090308), 0..4 per-frame wheel / exhaust effects (0x800B0180), 6 / 7 trails
 * (0x800924F4, vec = 3 offsets). slot s16 in a0. */
void crash_effect_spawn(s32 slot, u32 type, s32 alt, u32 vec);
#endif
