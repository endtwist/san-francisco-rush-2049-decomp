/* gamecore/ai/ai.h — physai hand ports of the AI driver and its path search
 * on the RDRAM mirror (docs/067). Conventions as gamecore/physics/physai.h:
 * N64 addresses in, callees through pp_call, .rodata constants read from the
 * mirror where the ROM reads them. */
#ifndef GC_AI_H
#define GC_AI_H
#include "physics/physai.h"

void ai_drive(u32 car);                                  /* 0x800E4B58 AI driver (per AI car, per step) */
void ai_steer_target(u32 car);                           /* 0x800E398C steering target / look-ahead */
void ai_path_search(u32 car, u32 a1, u32 a2);            /* 0x800E451C maxpath search */
s32  ai_path_nearest(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4); /* 0x800E4300 nearest path point */
#endif
