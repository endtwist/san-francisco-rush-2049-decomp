/* bx_mem.h — RDRAM-mirror access for the battle / ovl2 (image B) decomp.
 *
 * Every decompiled battle function reads and writes game state through an
 * 8 MB big-endian mirror of N64 RDRAM (the B.1 "RDRAM mirror" pattern used by
 * fe_menu.c). Addresses are the ROM's own virtual addresses (0x80xxxxxx);
 * accessors assemble bytes explicitly so lb/lh/lw semantics are exact on any
 * host (doc 035 bug #2). Pointers stored IN game memory stay 32-bit N64
 * addresses (u32), never host pointers.
 *
 * bx_mem must point at >= BX_MEM_SIZE bytes. The integration layer binds it to
 * gamecore/core's mirror; the test harness binds it to a de-swapped RDRAM dump.
 */
#ifndef BX_MEM_H
#define BX_MEM_H
#include <stdint.h>
#include <string.h>

#define BX_MEM_SIZE 0x00840000u   /* 8 MB RDRAM + 256 KB scratch (tests only) */

extern uint8_t *bx_mem;

typedef int8_t   s8;
typedef uint8_t  u8;
typedef int16_t  s16;
typedef uint16_t u16;
typedef int32_t  s32;
typedef uint32_t u32;
typedef float    f32;

void bx_fault(const char *what) __attribute__((noreturn));
#ifdef BX_ON_PP
/* Production binding (docs/068): the battle code runs on gamecore/core's
 * mirror through rt/pp_rt.h (gc_rdram + the 256 KB shadow scratch at phys
 * 8 MB, which also holds the shadow stack frames passed as `sp`). */
#include "pp_rt.h"
static inline u8 *bx_ptr(u32 a, u32 n) { return pp_p(a, n); }
static inline u32 bx_p(u32 a) { return a & 0x1FFFFFFFu; }
#else
/* KSEG0/1 -> physical; anything beyond the mirror (+ scratch) is a state the
 * ROM would fault on too (mipsi: bad address) -> bx_fault, never a host
 * out-of-bounds access. */
static inline u32 bx_p(u32 a)
{
    u32 p = a & 0x1FFFFFFFu;
    if (__builtin_expect(p > BX_MEM_SIZE - 4u, 0)) bx_fault("bad address");
    return p;
}
static inline u8 *bx_ptr(u32 a, u32 n) { (void)n; return bx_mem + bx_p(a); }
#endif

static inline u8  BU8(u32 a)  { return *bx_ptr(a, 1); }
static inline s8  BS8(u32 a)  { return (s8)*bx_ptr(a, 1); }
static inline u16 BU16(u32 a) { const u8 *p = bx_ptr(a, 2); return (u16)(p[0] << 8 | p[1]); }
static inline s16 BS16(u32 a) { return (s16)BU16(a); }
static inline u32 BU32(u32 a)
{
    const u8 *p = bx_ptr(a, 4);
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
static inline s32 BS32(u32 a) { return (s32)BU32(a); }
static inline f32 BF32(u32 a) { u32 u = BU32(a); f32 f; memcpy(&f, &u, 4); return f; }

static inline void WU8(u32 a, u32 v)  { *bx_ptr(a, 1) = (u8)v; }
static inline void WU16(u32 a, u32 v) { u8 *p = bx_ptr(a, 2); p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static inline void WU32(u32 a, u32 v)
{
    u8 *p = bx_ptr(a, 4);
    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}
static inline void WF32(u32 a, f32 f) { u32 u; memcpy(&u, &f, 4); WU32(a, u); }

static inline u32 f2u(f32 f) { u32 u; memcpy(&u, &f, 4); return u; }
static inline f32 u2f(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }

/* ROM float constants are named by their bit pattern so the value is exactly
 * the ROM's (no decimal round-trip). */
#define FC(bits) u2f(bits##u)

/* MIPS trunc.w.s / cvt.w.s(RM=nearest) semantics for in-range values. */
static inline s32 trunc_w(f32 f) { return (s32)f; }
/* bx_fault (above): a state the game does not survive (R4300 exception that
 * libultra turns into a stopped thread). Test harness: longjmps out of the
 * candidate (the oracle checks the ROM faulted too). Production: fatal. */
/* trunc.w.s / cvt.w.s(RZ). Out-of-range, infinite or NaN sources raise the
 * R4300's unmaskable Unimplemented Operation exception and the game thread
 * stops (docs/059 sec. 12; rt/pp_rt.h pp_f2i_s32): bx_fault. */
static inline s32 trunc_w_n64(f32 f)
{
    double v = (double)f;
    if (!(v > -2147483649.0 && v < 2147483648.0))
        bx_fault("FPE: float->int conversion out of range / NaN (R4300 Unimplemented Operation)");
    return (s32)v;
}
/* IDO float -> unsigned (ctc1 RZ; cvt.w.s; FCSR & 0x78 clear -> the word, a
 * negative word -> 0xFFFFFFFF). The flags-set retry arm (v - 2^31 | bit 31)
 * is IRIX-only: on the R4300 the first cvt.w traps first (rt/pp_rt.h
 * pp_f2i_u32), ROM e.g. 0x803931C4. */
static inline u32 cvt_u32_ido(f32 f)
{
    double v = (double)f;
    if (!(v > -2147483649.0 && v < 2147483648.0))
        bx_fault("FPE: float->unsigned conversion out of range / NaN (R4300 Unimplemented Operation)");
    { s32 w = (s32)v; return w < 0 ? 0xFFFFFFFFu : (u32)w; }
}
/* cvt.s.w of an unsigned byte loaded as s32, IDO's u32 -> float fixup
 * (bgez skip; else + 4294967296.0f): for a byte the value is >= 0. */
static inline f32 cvt_s_u32(u32 u)
{
    f32 f = (f32)(s32)u;
    if ((s32)u < 0) f = f + 4294967296.0f;
    return f;
}

/* Scratch allocator for N64-addressed temporaries that a decompiled function
 * must pass by pointer to a not-yet-decompiled (external) callee. Lives in the
 * mirror's scratch tail (never part of the 8 MB RDRAM image). */
u32 bx_scratch_alloc(u32 size);
void bx_scratch_reset(void);
#endif
