/*
 * physai — declarations of the car physics pipeline.
 *
 * Every phase takes the Car (native/types.h) and works on its members; the registry entries (the thunks that unpack the N64 address of
 * the car) are in the phase's own file. The pipeline runs phases A to G, then the integrator 0x800D0424.
 *
 * ROM: none (C header; ROM addresses are in the comments on the declarations)
 */
#ifndef GC_PHYSAI_H
#define GC_PHYSAI_H
#include "runtime/pp_rt.h"
#include "native/types.h"

/* pipeline 0x800E2A64 order: A B C D E F G, then the integrator 0x800D0424 */
/* native, taking the Car (their entries are in their own files): 0x800CF06C road (pa_phase_a.c), 0x800E23A4 phys_phase_b, 0x800E1540 phys_phase_f,
 * 0x800C6404 phys_wheel_pre_pass, 0x800C6AA0 phys_wheel_force, 0x800CED3C phys_phase_a_tail, 0x800C5644 phys_face_contact */
void phys_phase_c(Car *car);        /* 0x800E1C30 */
void phys_phase_d(Car *car);        /* 0x800E1AA0 */
void phys_phase_e(Car *car);        /* 0x800E15A0 */
void phys_phase_g(Car *car);        /* 0x800E114C */
/* origin, u, v: float[3]; basis, src, out: float[9] (rows of three); point: float[3] */
void wheel_contact_frame_build(const f32 *origin, const f32 *u, const f32 *v, f32 angle, const f32 *basis, const f32 *src, f32 *out, f32 *point); /* 0x800BCEE4 */
f32  phys_ground_speed(const f32 *vec);   /* 0x8008B3C8 */
#endif
