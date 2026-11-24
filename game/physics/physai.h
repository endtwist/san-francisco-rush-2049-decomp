/*
 * physai.h -- declarations of the car physics pipeline.
 *
 * Every phase takes the Car (native/types.h) and works on its members. The pipeline runs phases A to G, then the integrator (positions).
 *
 * ROM: none (C header)
 */
#ifndef GC_PHYSAI_H
#define GC_PHYSAI_H
#include "runtime/pp_rt.h"

/* pipeline order: road (phase A, pa_phase_a.c), phys_phase_b, phys_phase_c, phys_phase_d, phys_phase_e, phys_phase_f, phys_phase_g, then positions. The phases
 * take the Car (native/types.h) and are declared in their own files; phys_wheel_pre_pass, phys_wheel_force, phys_phase_a_tail and phys_face_contact are
 * the helpers of phase A. */
/* origin, u, v: float[3]; basis, src, out: float[9] (rows of three); point: float[3] */
void wheel_contact_frame_build(const f32 *origin, const f32 *u, const f32 *v, f32 angle, const f32 *basis, const f32 *src, f32 *out, f32 *point);
f32  phys_ground_speed(const f32 *vec);
#endif
