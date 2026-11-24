/*
 * ai.h -- declarations of the AI driver and its path search.
 *
 * The functions take the Car and CarData records of native/types.h.
 *
 * ROM: none (C header)
 */
#ifndef GC_AI_H
#define GC_AI_H
#include "physics/physai.h"
#include "native/types.h"

/* ai_drive.c: void ai_drive(Car *car), the per-step driver of one AI car */
/* ai_steer_target.c: the steering target and target speed of the car in a slot; ai_path_search.c: scores the four paths and sets the car's position on the
 * chosen one; ai_path_nearest.c: the point of a path nearest to a position */
void pp_ai_steer_target(s32 slot);
void pp_ai_path_search(s32 flag, Car *car, CarData *nav);
s32 pp_ai_path_nearest(const s16 *pos, s32 a_prev, s32 a_pt, s32 a_row, s32 a_cur);
#endif
