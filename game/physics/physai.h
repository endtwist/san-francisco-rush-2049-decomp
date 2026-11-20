/*
 * physai — declarations of the car physics pipeline on the RDRAM mirror.
 *
 * Every function takes N64 addresses (u32) into the mirror, as the ROM function takes
 * them in a0..a3 or on the stack, and reaches its callees through pp_call. A
 * constant the ROM loads from .rodata is read from the mirror at that address
 * (RO_F32 / RO_F64) rather than compiled in; literals left in the code are the
 * ROM's own instruction immediates (floats from lui/mtc1, strides, loop bounds,
 * struct offsets). Also defines the short accessors (LDF, STF, LDW, ...) and the
 * car (0x808 bytes from 0x8014A250) and race record (0x3B8 bytes from 0x80152818)
 * strides used by the pa_*.c files. The pipeline runs phases A to G, then the
 * integrator.
 *
 * ROM: none (C header; ROM addresses are in the comments on the declarations)
 */
#ifndef GC_PHYSAI_H
#define GC_PHYSAI_H
#include "runtime/pp_rt.h"

/* mirror accessors (short names for the hand ports) */
#define LDF(a)      pp_ld_f32(a)
#define STF(a, v)   pp_st_f32((a), (v))
#define LDW(a)      pp_ld_s32(a)
#define LDUW(a)     pp_ld_u32(a)
#define STW(a, v)   pp_st_s32((a), (v))
#define LDH(a)      pp_ld_s16(a)
#define LDUH(a)     pp_ld_u16(a)
#define STH(a, v)   pp_st_s16((a), (v))
#define LDB(a)      pp_ld_s8(a)
#define LDUB(a)     pp_ld_u8(a)
#define STB(a, v)   pp_st_s8((a), (v))
/* a .rodata constant of the ROM, read where the ROM reads it */
#define RO_F32(a)   pp_ld_f32(a)
#define RO_F64(a)   pp_ld_f64(a)

/* car struct array (0x808 bytes per car) and the per-car race record
 * (0x3B8 bytes) the physics reads through car+0x7C6 (slot) */
#define PA_CARS        0x8014A250u
#define PA_CAR_STRIDE  0x808u
#define PA_RECS        0x80152818u
#define PA_REC_STRIDE  0x3B8u

/* pipeline 0x800E2A64 order: A B C D E F G, then the integrator 0x800D0424 */
/* 0x800CF06C road: native (pa_phase_a.c), road(Car *) */
void phys_phase_b(u32 car);        /* 0x800E23A4 */
void phys_phase_c(u32 car);        /* 0x800E1C30 */
void phys_phase_d(u32 car);        /* 0x800E1AA0 */
void phys_phase_e(u32 car);        /* 0x800E15A0 */
void phys_phase_f(u32 car);        /* 0x800E1540 */
void phys_phase_g(u32 car);        /* 0x800E114C */
void phys_wheel_pre_pass(u32 car); /* 0x800C6404 */
void phys_wheel_force(u32 car, u32 tire_world, u32 out, u32 road_code, u32 basis, s32 wheel); /* 0x800C6AA0 */
void phys_contact_impulse(u32 a0, u32 a1, u32 a2, f32 a3, u32 s10, u32 s14, u32 s18, u32 s1c); /* 0x800BCEE4 */
void phys_input_smooth(u32 car);   /* 0x800E2F00 */
void phys_pre_sub(u32 car);        /* 0x800E31D4 */
void phys_flag_reset(u32 car);     /* 0x800CF290 */
f32  phys_ground_speed(u32 vec);   /* 0x8008B3C8 */
void phys_phase_a_tail(u32 car);   /* 0x800CED3C */
void phys_face_contact(u32 car, u32 face, u32 hit); /* 0x800C5644 (recursive) */
#endif
