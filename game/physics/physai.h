/* gamecore/physics/physai.h — physai hand ports of the car physics pipeline
 * on the RDRAM mirror (docs/067).
 *
 * Every function takes N64 addresses (u32) into the gamecore RDRAM mirror
 * (gc_rdram, accessed through gamecore/ported/rt/pp_rt.h) exactly as the ROM
 * function takes them in a0..a3 / the stack, and every callee is reached
 * through pp_call (validation: the ROM callee in mipsi; production: the
 * registered C port, e.g. these hand ports through physai_adapters.c).
 *
 * Constants: a value the ROM loads from .rodata (lwc1/ldc1 of a lui-based
 * address) is read from the mirror at that address (RO_F32/RO_F64), never
 * compiled in (docs/056 sec. 9); literals left in the code are the ROM's
 * own instruction immediates (lui/mtc1 floats, strides, loop bounds, struct
 * offsets). gamecore/physics/test/scan_literals.py enforces this.
 *
 * Validation: gamecore/physics/test/oracle_physai.c (ROM-vs-C, real states
 * + designed perturbations, branch coverage), test/mutate_physai.py. */
#ifndef GC_PHYSAI_H
#define GC_PHYSAI_H
#include "ported/rt/pp_rt.h"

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
void phys_phase_a(u32 car);        /* 0x800CF06C */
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
