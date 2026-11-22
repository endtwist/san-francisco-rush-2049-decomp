/*
 * ai.h — declarations for the AI driver and its path search.
 *
 * The functions take the native Car and CarData records (native/types.h).
 *
 * ROM: none (C header)
 */
#ifndef GC_AI_H
#define GC_AI_H
#include "physics/physai.h"
#include "native/types.h"

/* 0x800E4B58 AI driver (per AI car, per step): native (ai_drive.c), void ai_drive(Car *car) */
/* 0x800E398C steering target / look-ahead, 0x800E451C maxpath search, 0x800E4300 nearest path point: native (ai_steer_target.c, ai_path_search.c,
 * ai_path_nearest.c), typed; the registry adapters are in physics/physai_adapters.c */
void pp_ai_steer_target(s32 slot);
void pp_ai_path_search(s32 flag, Car *car, CarData *nav);
s32 pp_ai_path_nearest(const s16 *pos, s32 a_prev, s32 a_pt, s32 a_row, s32 a_cur);
#endif
