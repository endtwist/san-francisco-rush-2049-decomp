/* VENDORED COPY (debugmenu workstream) of gamecore/frontend/fe_ram.h — unmodified except include path. Validation oracle only. */
/* ============================================================================
 * gamecore/frontend — RDRAM mirror used by every decompiled ovl1 function.
 *
 * The N64 front-end code works on absolute KSEG0 addresses (0x80xxxxxx).
 * Ports keep those addresses verbatim and go through these accessors, so a
 * port reads exactly the bytes the MIPS code reads (big-endian, byte-
 * assembled => lw/lh/lb semantics are exact on any host).
 *
 * Memory map of the mirror:
 *   0x80000000..0x807FFFFF  8 MB RDRAM (loaded from a de-swapped dump)
 *   0x80800000..0x8080FFFF  64 KB "virtual stack" extension. Ports allocate
 *                           MIPS-sized stack frames here (fe_frame_push) so
 *                           pointers to stack locals passed to external
 *                           helpers are bit-identical to the ROM's. The
 *                           differential harness excludes this range.
 *
 * Several mirrors can exist (the differential harness runs the ROM code in
 * one and the port in another); fe_mem_select() picks the active one.
 *
 * This header is the narrow interface the core workstream's full RDRAM
 * shim can later replace (same function names).
 * ==========================================================================*/
#ifndef FE_RAM_H
#define FE_RAM_H

#include <stdint.h>
#include <string.h>

typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;
typedef float    f32;

#define FE_RDRAM_SIZE   0x800000u
#define FE_STACK_BASE   0x80800000u
#define FE_STACK_SIZE   0x10000u
#define FE_STACK_TOP    (FE_STACK_BASE + FE_STACK_SIZE - 0x100u)

typedef struct FeMem {
    u8 *rdram;               /* FE_RDRAM_SIZE bytes, big-endian */
    u8  stack[FE_STACK_SIZE];
    u32 sp;                  /* virtual stack pointer (ports) */
    u32 bad_access;          /* count of out-of-map accesses (loud) */
    u32 last_bad;
} FeMem;

extern FeMem *fe_mem;        /* active mirror */

FeMem *fe_mem_new(void);
void   fe_mem_free(FeMem *m);
void   fe_mem_select(FeMem *m);
void   fe_mem_copy(FeMem *dst, const FeMem *src);
/* load an 8 MB dump; auto-detects mupen64plus word-swapping via the ovl1
 * chunk magic FEDCBA98 @ 0x8038A3E0 (or the boot lui @ 0x80000400). */
int    fe_mem_load_dump(FeMem *m, const char *path);
/* load raw big-endian bytes at addr (fixture slices) */
int    fe_mem_load_slice(FeMem *m, u32 addr, const char *path);

static inline u8 *fe_ptr(u32 a)
{
    if (a >= 0x80000000u && a < 0x80000000u + FE_RDRAM_SIZE)
        return &fe_mem->rdram[a - 0x80000000u];
    if (a >= FE_STACK_BASE && a < FE_STACK_BASE + FE_STACK_SIZE)
        return &fe_mem->stack[a - FE_STACK_BASE];
    fe_mem->bad_access++;
    fe_mem->last_bad = a;
    return 0;
}

static inline u8  fe_r8(u32 a)  { u8 *p = fe_ptr(a); return p ? p[0] : 0; }
static inline s8  fe_rs8(u32 a) { return (s8)fe_r8(a); }
static inline u16 fe_r16(u32 a) { u8 *p = fe_ptr(a); return p ? (u16)(p[0] << 8 | p[1]) : 0; }
static inline s16 fe_rs16(u32 a){ return (s16)fe_r16(a); }
static inline u32 fe_r32(u32 a)
{
    u8 *p = fe_ptr(a);
    return p ? ((u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]) : 0;
}
static inline s32 fe_rs32(u32 a) { return (s32)fe_r32(a); }
static inline f32 fe_rf32(u32 a) { u32 v = fe_r32(a); f32 f; memcpy(&f, &v, 4); return f; }

static inline void fe_w8(u32 a, u32 v)  { u8 *p = fe_ptr(a); if (p) p[0] = (u8)v; }
static inline void fe_w16(u32 a, u32 v) { u8 *p = fe_ptr(a); if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; } }
static inline void fe_w32(u32 a, u32 v)
{
    u8 *p = fe_ptr(a);
    if (p) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
}
static inline void fe_wf32(u32 a, f32 f) { u32 v; memcpy(&v, &f, 4); fe_w32(a, v); }
static inline u32  fe_f2u(f32 f) { u32 v; memcpy(&v, &f, 4); return v; }
static inline f32  fe_u2f(u32 v) { f32 f; memcpy(&f, &v, 4); return f; }

/* virtual stack frames: size = the MIPS function's frame (addiu sp,-N) */
static inline u32 fe_frame_push(u32 size) { fe_mem->sp -= size; return fe_mem->sp; }
static inline void fe_frame_pop(u32 size) { fe_mem->sp += size; }

/* MIPS FPU single ops. Ports compile with -ffp-contract=off so a*b+c is
 * two IEEE-single roundings, exactly like mul.s followed by add.s. */
static inline s32 fe_trunc_w_s(f32 f) { return (s32)f; }   /* trunc.w.s */

#endif
