/*
 * ai.h — declarations for the AI driver and its path search.
 *
 * The functions work on the RDRAM mirror: N64 addresses go in, callees are
 * reached through pp_call, and .rodata constants are read from the mirror
 * where the ROM reads them (conventions as physics/physai.h).
 *
 * ROM: none (C header)
 */
#ifndef GC_AI_H
#define GC_AI_H
#include "physics/physai.h"

void ai_drive(u32 car);                                  /* 0x800E4B58 AI driver (per AI car, per step) */
void ai_steer_target(u32 car);                           /* 0x800E398C steering target / look-ahead */
void ai_path_search(u32 car, u32 a1, u32 a2);            /* 0x800E451C maxpath search */
s32  ai_path_nearest(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4); /* 0x800E4300 nearest path point */
#endif
