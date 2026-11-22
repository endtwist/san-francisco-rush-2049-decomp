/*
 * pp_rt — runtime for the ported game functions.
 *
 * Every N64 pointer is a u32 N64 virtual address, and every access to non-register storage is a
 * typed big-endian load or store on the RDRAM mirror (gc_rdram, 8 MB, the exact N64 bytes).
 * Memory-resident locals live in a shadow stack frame (PP_FRAME) in a 256 KB scratch region just
 * above RDRAM (physical 0x00800000..0x0083FFFF), so a callee that writes through &local sees N64
 * semantics; the scratch is never part of gc_rdram, so the oracle never compares it. Calls to
 * functions outside the generated file go through pp_call_<ret>(addr, sig, label, n, PPArg...)
 * into the registry (pp_registry.c): a registered C implementation (hand port adapter, override
 * or generated) or, for an unported callee, pp_unported_call(): the ROM in the validation interpreter in the
 * validation build, a loud stub in production (never silently ROM code). Call pp_rt_init()
 * once before running ported code (production: after gc_rdram_init(); validation: after
 * pointing gc_rdram at the validation interpreter memory).
 *
 * ROM: none (C helper)
 */
#ifndef PP_RT_H
#define PP_RT_H
#include "core.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

#define PP_SCRATCH_SIZE 0x00040000u                     /* shadow stacks */
#define PP_MEM_SIZE     (GC_RDRAM_SIZE + PP_SCRATCH_SIZE)
#define PP_STACK_TOP    0x8083FF00u                     /* default shadow sp */

extern u8 *pp_scratch;              /* PP_SCRATCH_SIZE bytes at phys 8 MB */
extern u32 pp_sp;                   /* shadow stack pointer (N64 address) */
void pp_rt_init(void);              /* idempotent; sets pp_scratch, pp_sp */
void pp_fault(const char *what, u32 addr);   /* longjmps if armed, else fatal */
u8  *pp_p_slow(u32 a, u32 n);

#ifdef PP_CALLREC
/* Per-call recording build (tools/native/record_calls.py; pp_registry.c, "PP_CALLREC"): every access to RDRAM or the
 * shadow stack goes through pp_p, which reports the touched words to the active call frames. */
extern int pp_cr_active;
void pp_cr_touch(u32 a, u32 n);
#endif
static inline u8 *pp_p(u32 a, u32 n)
{
#ifdef PP_CALLREC
    if (__builtin_expect(pp_cr_active, 0)) pp_cr_touch(a, n);
#endif
    u32 p = a & 0x1FFFFFFFu;
    if (__builtin_expect(a >= 0x80000000u && a < 0xC0000000u && p + n <= GC_RDRAM_SIZE && gc_rdram != 0, 1))
        return gc_rdram + p;
    return pp_p_slow(a, n);
}
#ifdef PP_TRACE
/* Recording build (tools/refactor/record_access.sh; PP_TRACE=1 in the environment of tools/playable/run):
 * every pp_ld_* / pp_st_* is logged twice in pp_registry.c and the tables are written at exit:
 *   v1  (running port, RDRAM address, width, signed/unsigned/float, read/write) -> count   ($PP_TRACE_OUT)
 *   v2  per SOURCE SITE (file, line, the address expression as written (#a), enclosing C function, width/kind/rw):
 *       count and the set of RDRAM addresses seen (capped), each with the heap allocation it falls in
 *       ($PP_TRACE_SITE_OUT). The accessors are macros here so that __FILE__/__LINE__/#a/__func__
 *       name the call site and the expression: `pp_ld_u32(obj + 496)` is recorded with text "obj + 496", the base
 *       is address - 496 (tools/refactor/site_trace.py splits the text into base + constant). Off by default: the default build compiles the
 *       accessors below the #else, unchanged. */
void pp_trace_rec(u32 a, unsigned wkind);
void pp_trace_alloc(u32 payload);
void pp_trace_site(u32 a, unsigned wkind, const char *file, unsigned line, const char *txt, const char *fn);
#define PP_TRS(a, w, k, rw, F, L, C, N) do { u32 _ta = (a); pp_trace_rec(_ta, (w) | ((unsigned)(k) << 8) | ((unsigned)(rw) << 16)); \
    pp_trace_site(_ta, (w) | ((unsigned)(k) << 8) | ((unsigned)(rw) << 16), F, L, C, N); } while (0)
#define PP_SITEP const char *_f, unsigned _l, const char *_c, const char *_n
static inline u32 pp_ld_u32_(u32 a) { u8 *b = pp_p(a, 4);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static inline void pp_st_u32_(u32 a, u32 v) { u8 *b = pp_p(a, 4);
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static inline u8  pp_ld_u8_x (u32 a, PP_SITEP) { PP_TRS(a, 1, 'u', 'R', _f, _l, _c, _n); return *pp_p(a, 1); }
static inline s8  pp_ld_s8_x (u32 a, PP_SITEP) { PP_TRS(a, 1, 's', 'R', _f, _l, _c, _n); return (s8)*pp_p(a, 1); }
static inline u16 pp_ld_u16_x(u32 a, PP_SITEP) { PP_TRS(a, 2, 'u', 'R', _f, _l, _c, _n); u8 *b = pp_p(a, 2); return (u16)(b[0] << 8 | b[1]); }
static inline s16 pp_ld_s16_x(u32 a, PP_SITEP) { PP_TRS(a, 2, 's', 'R', _f, _l, _c, _n); u8 *b = pp_p(a, 2); return (s16)(u16)(b[0] << 8 | b[1]); }
static inline u32 pp_ld_u32_x(u32 a, PP_SITEP) { PP_TRS(a, 4, 'u', 'R', _f, _l, _c, _n); return pp_ld_u32_(a); }
static inline s32 pp_ld_s32_x(u32 a, PP_SITEP) { PP_TRS(a, 4, 's', 'R', _f, _l, _c, _n); return (s32)pp_ld_u32_(a); }
static inline u64 pp_ld_u64_x(u32 a, PP_SITEP) { PP_TRS(a, 8, 'u', 'R', _f, _l, _c, _n); return (u64)pp_ld_u32_(a) << 32 | pp_ld_u32_(a + 4); }
static inline s64 pp_ld_s64_x(u32 a, PP_SITEP) { PP_TRS(a, 8, 's', 'R', _f, _l, _c, _n); return (s64)((u64)pp_ld_u32_(a) << 32 | pp_ld_u32_(a + 4)); }
static inline f32 pp_ld_f32_x(u32 a, PP_SITEP) { PP_TRS(a, 4, 'f', 'R', _f, _l, _c, _n); u32 u = pp_ld_u32_(a); f32 f; memcpy(&f, &u, 4); return f; }
static inline f64 pp_ld_f64_x(u32 a, PP_SITEP) { PP_TRS(a, 8, 'f', 'R', _f, _l, _c, _n); u64 u = (u64)pp_ld_u32_(a) << 32 | pp_ld_u32_(a + 4); f64 f; memcpy(&f, &u, 8); return f; }
static inline u8  pp_st_u8_x (u32 a, u8 v, PP_SITEP)  { PP_TRS(a, 1, 'u', 'W', _f, _l, _c, _n); *pp_p(a, 1) = v; return v; }
static inline s8  pp_st_s8_x (u32 a, s8 v, PP_SITEP)  { PP_TRS(a, 1, 's', 'W', _f, _l, _c, _n); *pp_p(a, 1) = (u8)v; return v; }
static inline u16 pp_st_u16_x(u32 a, u16 v, PP_SITEP) { PP_TRS(a, 2, 'u', 'W', _f, _l, _c, _n); u8 *b = pp_p(a, 2); b[0] = (u8)(v >> 8); b[1] = (u8)v; return v; }
static inline s16 pp_st_s16_x(u32 a, s16 v, PP_SITEP) { PP_TRS(a, 2, 's', 'W', _f, _l, _c, _n); u8 *b = pp_p(a, 2); b[0] = (u8)((u16)v >> 8); b[1] = (u8)v; return v; }
static inline u32 pp_st_u32_x(u32 a, u32 v, PP_SITEP) { PP_TRS(a, 4, 'u', 'W', _f, _l, _c, _n); pp_st_u32_(a, v); return v; }
static inline s32 pp_st_s32_x(u32 a, s32 v, PP_SITEP) { PP_TRS(a, 4, 's', 'W', _f, _l, _c, _n); pp_st_u32_(a, (u32)v); return v; }
static inline u64 pp_st_u64_x(u32 a, u64 v, PP_SITEP) { PP_TRS(a, 8, 'u', 'W', _f, _l, _c, _n); pp_st_u32_(a, (u32)(v >> 32)); pp_st_u32_(a + 4, (u32)v); return v; }
static inline s64 pp_st_s64_x(u32 a, s64 v, PP_SITEP) { PP_TRS(a, 8, 's', 'W', _f, _l, _c, _n); pp_st_u32_(a, (u32)((u64)v >> 32)); pp_st_u32_(a + 4, (u32)v); return v; }
static inline f32 pp_st_f32_x(u32 a, f32 v, PP_SITEP) { PP_TRS(a, 4, 'f', 'W', _f, _l, _c, _n); u32 u; memcpy(&u, &v, 4); pp_st_u32_(a, u); return v; }
static inline f64 pp_st_f64_x(u32 a, f64 v, PP_SITEP) { PP_TRS(a, 8, 'f', 'W', _f, _l, _c, _n); u64 u; memcpy(&u, &v, 8); pp_st_u32_(a, (u32)(u >> 32)); pp_st_u32_(a + 4, (u32)u); return v; }
/* the plain (site-less) names stay functions for the _Generic of LD/ST (state.h); their site is "-" */
static inline u8 (pp_ld_u8)(u32 a) { return pp_ld_u8_x(a, "-", 0, "-", "-"); }
static inline u8 (pp_st_u8)(u32 a, u8 v) { return pp_st_u8_x(a, v, "-", 0, "-", "-"); }
static inline s8 (pp_ld_s8)(u32 a) { return pp_ld_s8_x(a, "-", 0, "-", "-"); }
static inline s8 (pp_st_s8)(u32 a, s8 v) { return pp_st_s8_x(a, v, "-", 0, "-", "-"); }
static inline u16 (pp_ld_u16)(u32 a) { return pp_ld_u16_x(a, "-", 0, "-", "-"); }
static inline u16 (pp_st_u16)(u32 a, u16 v) { return pp_st_u16_x(a, v, "-", 0, "-", "-"); }
static inline s16 (pp_ld_s16)(u32 a) { return pp_ld_s16_x(a, "-", 0, "-", "-"); }
static inline s16 (pp_st_s16)(u32 a, s16 v) { return pp_st_s16_x(a, v, "-", 0, "-", "-"); }
static inline u32 (pp_ld_u32)(u32 a) { return pp_ld_u32_x(a, "-", 0, "-", "-"); }
static inline u32 (pp_st_u32)(u32 a, u32 v) { return pp_st_u32_x(a, v, "-", 0, "-", "-"); }
static inline s32 (pp_ld_s32)(u32 a) { return pp_ld_s32_x(a, "-", 0, "-", "-"); }
static inline s32 (pp_st_s32)(u32 a, s32 v) { return pp_st_s32_x(a, v, "-", 0, "-", "-"); }
static inline u64 (pp_ld_u64)(u32 a) { return pp_ld_u64_x(a, "-", 0, "-", "-"); }
static inline u64 (pp_st_u64)(u32 a, u64 v) { return pp_st_u64_x(a, v, "-", 0, "-", "-"); }
static inline s64 (pp_ld_s64)(u32 a) { return pp_ld_s64_x(a, "-", 0, "-", "-"); }
static inline s64 (pp_st_s64)(u32 a, s64 v) { return pp_st_s64_x(a, v, "-", 0, "-", "-"); }
static inline f32 (pp_ld_f32)(u32 a) { return pp_ld_f32_x(a, "-", 0, "-", "-"); }
static inline f32 (pp_st_f32)(u32 a, f32 v) { return pp_st_f32_x(a, v, "-", 0, "-", "-"); }
static inline f64 (pp_ld_f64)(u32 a) { return pp_ld_f64_x(a, "-", 0, "-", "-"); }
static inline f64 (pp_st_f64)(u32 a, f64 v) { return pp_st_f64_x(a, v, "-", 0, "-", "-"); }
#define pp_ld_u8(a) pp_ld_u8_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_u8(a, v) pp_st_u8_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_s8(a) pp_ld_s8_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_s8(a, v) pp_st_s8_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_u16(a) pp_ld_u16_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_u16(a, v) pp_st_u16_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_s16(a) pp_ld_s16_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_s16(a, v) pp_st_s16_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_u32(a) pp_ld_u32_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_u32(a, v) pp_st_u32_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_s32(a) pp_ld_s32_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_s32(a, v) pp_st_s32_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_u64(a) pp_ld_u64_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_u64(a, v) pp_st_u64_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_s64(a) pp_ld_s64_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_s64(a, v) pp_st_s64_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_f32(a) pp_ld_f32_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_f32(a, v) pp_st_f32_x((a), (v), __FILE__, __LINE__, #a, __func__)
#define pp_ld_f64(a) pp_ld_f64_x((a), __FILE__, __LINE__, #a, __func__)
#define pp_st_f64(a, v) pp_st_f64_x((a), (v), __FILE__, __LINE__, #a, __func__)
#else
/* gc_mem_ops (core.h): set once the native state is the game's memory (nat_attach); until then, and in builds that never attach, the mirror */
static inline u8  pp_ld_u8 (u32 a) { if (__builtin_expect(gc_mem_ops != 0, 1)) return gc_mem_ops->r8(a); return *pp_p(a, 1); }
static inline s8  pp_ld_s8 (u32 a) { return (s8)pp_ld_u8(a); }
static inline u16 pp_ld_u16(u32 a) { if (__builtin_expect(gc_mem_ops != 0, 1)) return gc_mem_ops->r16(a); u8 *b = pp_p(a, 2); return (u16)(b[0] << 8 | b[1]); }
static inline s16 pp_ld_s16(u32 a) { return (s16)pp_ld_u16(a); }
static inline u32 pp_ld_u32(u32 a) { if (__builtin_expect(gc_mem_ops != 0, 1)) return gc_mem_ops->r32(a); u8 *b = pp_p(a, 4);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static inline s32 pp_ld_s32(u32 a) { return (s32)pp_ld_u32(a); }
static inline u64 pp_ld_u64(u32 a) { return (u64)pp_ld_u32(a) << 32 | pp_ld_u32(a + 4); }
static inline s64 pp_ld_s64(u32 a) { return (s64)pp_ld_u64(a); }
static inline f32 pp_ld_f32(u32 a) { u32 u = pp_ld_u32(a); f32 f; memcpy(&f, &u, 4); return f; }
static inline f64 pp_ld_f64(u32 a) { u64 u = pp_ld_u64(a); f64 f; memcpy(&f, &u, 8); return f; }

/* stores return the stored value (C assignment is an expression) */
static inline u8  pp_st_u8 (u32 a, u8 v)  { if (__builtin_expect(gc_mem_ops != 0, 1)) gc_mem_ops->w8(a, v); else *pp_p(a, 1) = v; return v; }
static inline s8  pp_st_s8 (u32 a, s8 v)  { pp_st_u8(a, (u8)v); return v; }
static inline u16 pp_st_u16(u32 a, u16 v) { if (__builtin_expect(gc_mem_ops != 0, 1)) { gc_mem_ops->w16(a, v); return v; } u8 *b = pp_p(a, 2); b[0] = (u8)(v >> 8); b[1] = (u8)v; return v; }
static inline s16 pp_st_s16(u32 a, s16 v) { pp_st_u16(a, (u16)v); return v; }
static inline u32 pp_st_u32(u32 a, u32 v) { if (__builtin_expect(gc_mem_ops != 0, 1)) { gc_mem_ops->w32(a, v); return v; } u8 *b = pp_p(a, 4);
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; return v; }
static inline s32 pp_st_s32(u32 a, s32 v) { pp_st_u32(a, (u32)v); return v; }
static inline u64 pp_st_u64(u32 a, u64 v) { pp_st_u32(a, (u32)(v >> 32)); pp_st_u32(a + 4, (u32)v); return v; }
static inline s64 pp_st_s64(u32 a, s64 v) { pp_st_u64(a, (u64)v); return v; }
static inline f32 pp_st_f32(u32 a, f32 v) { u32 u; memcpy(&u, &v, 4); pp_st_u32(a, u); return v; }
static inline f64 pp_st_f64(u32 a, f64 v) { u64 u; memcpy(&u, &v, 8); pp_st_u64(a, u); return v; }
#endif
static inline u32 pp_copy(u32 d, u32 s, u32 n)
{   /* d and s may live in different backing stores (RDRAM / scratch) */
    if (!n) return d;
    if (__builtin_expect(gc_mem_ops != 0, 1)) { gc_mem_ops->copy(d, s, n); return d; }
    u8 *dp = pp_p(d, n), *sp = pp_p(s, n);
    memmove(dp, sp, n);
    return d;
}
static inline void pp_zero(u32 d, u32 n) { if (!n) return; if (__builtin_expect(gc_mem_ops != 0, 1)) gc_mem_ops->zero(d, n); else memset(pp_p(d, n), 0, n); }

/* MIPS semantics the host C would otherwise leave undefined.
 * float->int: IDO emits cvt.w.s/d (or trunc.w) under round-to-zero. An
 * out-of-range, infinite or NaN source does NOT give the IEEE 0x7FFFFFFF on the
 * R4300: the FPU raises the unmaskable Unimplemented Operation exception and
 * libultra's __osException stops the faulting thread (panic path ROM
 * 0x8000CEAC, OS_EVENT_FAULT): the game dies. The port does the same: a loud
 * fault (the oracle sees REF and CAND both fault).
 * Narrow destinations take the low bits of the word (sh/sb). */
#define PP_CVT_INRANGE(v) ((v) > -2147483649.0 && (v) < 2147483648.0)
static inline s32 pp_f2i_s32(f64 v) {
    if (!PP_CVT_INRANGE(v)) pp_fault("FPE: float->int conversion out of range / NaN (R4300 Unimplemented Operation; the game thread stops)", 0);
    return (s32)v; }
static inline s16 pp_f2i_s16(f64 v) { return (s16)pp_f2i_s32(v); }
static inline s8  pp_f2i_s8 (f64 v) { return (s8)pp_f2i_s32(v); }
/* IDO's float->unsigned sequence (ROM e.g. 0x800F5DF0): ctc1 RZ; cvt.w; FCSR
 * flags (andi 0x78) clear -> the word, except a negative one gives 0xFFFFFFFF
 * (bltz). Its other arm (flags set: retry on v - 2^31, OR bit 31) is written
 * for IRIX, whose kernel emulates the trapped conversion; on the R4300 the
 * first cvt.w of |v| >= 2^31 / NaN traps (Unimplemented Operation) before the
 * flag test, so that arm is never reached alive: fault, as the ROM does.
 * IDO uses it for every unsigned destination (u8/u16 stores take the low bits). */
static inline u32 pp_f2i_u32(f64 v) {
    if (!PP_CVT_INRANGE(v)) pp_fault("FPE: float->unsigned conversion out of range / NaN (R4300 Unimplemented Operation; the game thread stops)", 0);
    { s32 w = (s32)v; return w < 0 ? 0xFFFFFFFFu : (u32)w; } }
static inline u16 pp_f2i_u16(f64 v) { return (u16)pp_f2i_u32(v); }
static inline u8  pp_f2i_u8 (f64 v) { return (u8)pp_f2i_u32(v); }
static inline s64 pp_f2i_s64(f64 v) { return (s64)v; }
static inline u64 pp_f2i_u64(f64 v) { return (u64)v; }
#define pp_cv_s32 pp_f2i_s32
#define pp_cv_s16 pp_f2i_s16
#define pp_cv_u16 pp_f2i_u16
#define pp_cv_s8  pp_f2i_s8
#define pp_cv_u8  pp_f2i_u8
#define pp_cv_u32 pp_f2i_u32
/* div/rem: IDO guards /0 with `break 7` (game would crash); INT_MIN/-1
 * leaves INT_MIN. Host: report /0 as a fault, define the overflow case. */
static inline s32 pp_div_s32(s32 a, s32 b) { if (!b) pp_fault("division by zero", 0);
    return (a == INT32_MIN && b == -1) ? a : a / b; }
static inline s32 pp_rem_s32(s32 a, s32 b) { if (!b) pp_fault("division by zero", 0);
    return (b == -1) ? 0 : a % b; }
static inline u32 pp_div_u32(u32 a, u32 b) { if (!b) pp_fault("division by zero", 0); return a / b; }
static inline u32 pp_rem_u32(u32 a, u32 b) { if (!b) pp_fault("division by zero", 0); return a % b; }
static inline s64 pp_div_s64(s64 a, s64 b) { if (!b) pp_fault("division by zero", 0); return a / b; }
static inline s64 pp_rem_s64(s64 a, s64 b) { if (!b) pp_fault("division by zero", 0); return a % b; }
static inline u64 pp_div_u64(u64 a, u64 b) { if (!b) pp_fault("division by zero", 0); return a / b; }
static inline u64 pp_rem_u64(u64 a, u64 b) { if (!b) pp_fault("division by zero", 0); return a % b; }

/* shadow stack frame: allocated in the scratch region, released at scope exit */
/* pp_frame_top: pp_sp just above the innermost live shadow frame (its
 * caller's sp); pp_frame_rom_sp: pp_sp of the innermost live frame if that
 * frame was declared ROM-exact (PP_FRAME_ROM), else 0. Maintained by the
 * frame macros and pp_run_port; the validation fallback uses them to place a
 * ROM callee at the ROM's own sp (rt/pp_fallback_rom.c pp_fallback_sp).
 *   PP_FRAME(fp, size)      packed shadow frame (generated ports, most hand
 *                           ports): locals from fp upward, no outgoing area
 *   PP_FRAME_ROM(fp, size)  the ROM's own frame: size = the function's
 *                           `addiu sp,sp,-size`, locals at the ROM's sp
 *                           offsets, the o32 outgoing-argument area at its
 *                           bottom free -> ROM callees run at pp_sp exactly */
extern u32 pp_frame_top, pp_frame_rom_sp;
typedef struct { u32 sp, top, rom; } pp_frame_save_;
static inline void pp_pop_(pp_frame_save_ *saved) { pp_sp = saved->sp; pp_frame_top = saved->top; pp_frame_rom_sp = saved->rom; }
#define PP_FRAME(fp, size) \
    pp_frame_save_ _pp_saved __attribute__((cleanup(pp_pop_))) = { pp_sp, pp_frame_top, pp_frame_rom_sp }; \
    u32 fp = (pp_frame_top = pp_sp, pp_frame_rom_sp = 0, pp_sp = (pp_sp - (u32)(size)) & ~7u)
#define PP_FRAME_ROM(fp, size) \
    pp_frame_save_ _pp_saved __attribute__((cleanup(pp_pop_))) = { pp_sp, pp_frame_top, pp_frame_rom_sp }; \
    u32 fp = (pp_frame_top = pp_sp, pp_sp = (pp_sp - (u32)(size)) & ~7u, pp_frame_rom_sp = pp_sp)

/* cross-function calls (o32 argument classes: i=32-bit int/ptr, f=float,
 * d=double, l=64-bit int) */
typedef struct { char k; union { u32 i; f32 f; f64 d; u64 l; } v; } PPArg;
static inline PPArg pp_ai(u32 v) { PPArg a; a.k = 'i'; a.v.i = v; return a; }
static inline PPArg pp_af(f32 v) { PPArg a; a.k = 'f'; a.v.f = v; return a; }
static inline PPArg pp_ad(f64 v) { PPArg a; a.k = 'd'; a.v.d = v; return a; }
static inline PPArg pp_al(u64 v) { PPArg a; a.k = 'l'; a.v.l = v; return a; }
typedef struct { u32 i; u32 i2; f32 f; f64 d; } PPRet;
/* every thunk sees PP_MAXARGS PPArgs. pp_call_* collect up
 * to PP_MAXARGS (a vararg callee such as text_printf 0x800BE9E8 may take 17
 * words) and zero-fill the rest ('i' 0), so a thunk reading past the caller's
 * count reads 0, never stack garbage; pp_call() pads a shorter caller array
 * the same way. A call with more than PP_MAXARGS arguments is fatal. */
#define PP_MAXARGS 32
PPRet pp_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
void  pp_call_v(u32 addr, const char *sig, const char *label, int n, ...);
u32   pp_call_i(u32 addr, const char *sig, const char *label, int n, ...);
f32   pp_call_f(u32 addr, const char *sig, const char *label, int n, ...);
f64   pp_call_d(u32 addr, const char *sig, const char *label, int n, ...);
u64   pp_call_l(u32 addr, const char *sig, const char *label, int n, ...);

/* ---- registry ------------------------------------------------------------
 * One PPPortInfo per implementation. origin: 'g' generated (gen/), 'o'
 * override (overrides/), 'h' hand-port adapter (hand/). */
typedef PPRet (*pp_thunk)(const PPArg *args);
typedef struct {
    const char *name; u32 addr; const char *sig; char ret; int rbits; pp_thunk fn; char origin;
} PPPortInfo;
/* gen/registry.c: every generated-or-override port, sorted by addr, NULL end */
extern const PPPortInfo *const pp_registry[];
extern const int pp_registry_count;
/* Hand-port adapters (hand/hand_adapters.c, optional): hand ports that run on
 * the mirror. Hand ports are PRIMARY: once installed (pp_hand_install(), which
 * sets pp_hand_table), dispatch prefers them. NULL = none installed. */
extern const PPPortInfo *const *pp_hand_table;
void pp_hand_install(void);                       /* defined in hand_adapters.c */
/* Hand-port auto-discovery: every game/<subsystem>/<key>_adapters.c
 * (key = [a-z0-9_]+, not "hand") is compiled into the validation build and its
 *     const PPPortInfo *const *hand_<key>_register(void);
 * (a NULL-terminated table: same addr/sig/ret as the generated pp_info_<name>
 * if any, origin 'h') is merged by pp_hand_install() after the built-ins of
 * hand_adapters.c. The Makefile generates the call list from the glob; nobody
 * edits hand_adapters.c to add a lane. An entry for an address already present
 * replaces it (and says so on stderr). Hand-port sources an adapter needs:
 * #include them into the adapter TU, or list them in hand/<key>_adapters.mk as
 * `HAND_SRCS += $(GC)/<dir>/<file>.c`. The oracle also links the host shims
 * (shims/, pp_shim_lookup) for adapters that dispatch through them. */
void pp_hand_add(const PPPortInfo *info);
void pp_hand_add_list(const PPPortInfo *const *list);   /* NULL-terminated */
/* registration provenance (shipped-port audit: tools/playable/run --list-ports):
 * pp_hand_add_list_from records SRC for every entry of the list; pp_hand_set_source(SRC)
 * labels every later pp_hand_add / pp_hand_add_list until pp_hand_set_source(NULL);
 * pp_hand_source() reads an entry's label back (NULL: *pc = code address of the
 * registering call). Returns 0 when info is not in the table. */
void pp_hand_add_list_from(const char *src, const PPPortInfo *const *list);
void pp_hand_set_source(const char *src);
int pp_hand_source(const PPPortInfo *info, const char **src, const void **pc);
int pp_hand_count(void);
/* hand entries that replaced an earlier hand entry at the same address (two
 * lanes registering one ROM function): the registry check (test/regcheck.c)
 * fails on any. Returns the count; fills up to max pairs. */
int pp_hand_replacements(const PPPortInfo **was, const PPPortInfo **now, int max);
/* Production start-up: pp_rt_init() -- and the first pp_call if
 * nobody called it -- runs pp_registry_init_hook() once. rt/pp_registry.c has
 * a weak no-op; the merged production registry (tools/port/merge.py,
 * registry_prod.c) defines it as pp_hand_install(), so production always
 * dispatches hand > registry > fallback. Validation builds keep the no-op and
 * install (or not) explicitly. */
void pp_registry_init_hook(void);

const PPPortInfo *pp_lookup(u32 addr);            /* dispatch target or NULL */
const PPPortInfo *pp_lookup_generated(u32 addr);  /* gen/override only */
const PPPortInfo *pp_lookup_hand(u32 addr);       /* hand adapter only */
const PPPortInfo *pp_lookup_name(const char *name);

/* Dispatch policy. 1 (default, production): a callee with a C port runs as C.
 * 0 (oracle isolation): every pp_call goes to pp_unported_call (ROM in the validation interpreter),
 * so a REF/CAND diff isolates the function under test.
 * pp_use_hand: 1 (default) hand adapters win over generated code. */
extern int pp_prefer_ports;
extern int pp_use_hand;
extern long pp_port_calls, pp_unported_calls;

/* The port currently running (set by pp_call / pp_run_port, NULL outside any)
 * and pp_sp at its entry: the validation fallback derives the ROM callee's
 * stack pointer from them (rt/pp_fallback_rom.c). Drivers that
 * call a port's thunk directly use pp_run_port(); after a longjmp out of a port
 * call pp_port_reset(). */
extern const PPPortInfo *pp_cur_port;
extern u32 pp_cur_entry_sp;
PPRet pp_run_port(const PPPortInfo *p, const PPArg *args);
/* optional observer of every port entry through pp_run_port / pp_call (NULL = off):
 * tools/port/bootcap.c records which ports a booted game reaches */
extern void (*pp_port_reach_hook)(const PPPortInfo *p);
void pp_port_reset(void);
/* argument count the CALLER passed to the running port (pp_call's n; for a
 * driver calling pp_run_port directly: pp_call_nargs if set >= 0 just before,
 * else strlen(sig)). Vararg ports and the overlay dispatch read it. */
extern int pp_cur_nargs, pp_call_nargs;

/* ---- overlay-aware dispatch ----------------------------
 * Two code images share 0x8038A400..0x803BB380: image A (front end, ROM
 * *(0x8002B020), loader flag s8 0x8011ED00 "Start") and image B (battle / stunt
 * HUD, weapons, *(0x8002B024), flag s8 0x8011ED04 "Extra"); the game's own
 * loader PrevMaxPath 0x800A11E4 sets the flag after inflating the image and the
 * unloader clears it. A `jal` into the region runs whatever image is resident,
 * so a port of an overlay function is only that function while its image is
 * resident. pp_ovl_resident() reads the game's flags (0 none, 1 A, 2 B);
 * pp_ovl_dispatch(image, fn, a) runs fn when `image` is resident, else hands
 * the call to pp_unported_call with the caller's arguments (validation: the
 * resident ROM bytes run in mipsi; production: loud stub). Callers of an
 * overlay address pass the ROM's full o32 register state (regcheck accepts
 * extra arguments there: the callee is image-dependent). */
#define PP_OVL_LO 0x8038A400u
#define PP_OVL_HI 0x803BB380u
#define PP_OVL_FLAG_A 0x8011ED00u
#define PP_OVL_FLAG_B 0x8011ED04u
int pp_ovl_resident(void);
PPRet pp_ovl_dispatch(int image, pp_thunk fn, const PPArg *args);

/* Fallback for an address with no port (or pp_prefer_ports == 0).
 * pp_fallback_rom.c (validation) / pp_fallback_stub.c (production). */
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
/* production stub sink counters (rt/pp_fallback_stub.c):
 * pp_stub_stats = CUMULATIVE per-address calls since process start (never
 * reset: a frame loop cannot hide a stub); pp_stub_frame_stats = calls since
 * the last pp_stub_frame_mark() (the per-frame view). pp_stub_stats_reset()
 * is kept for old callers and only starts a new per-frame window. */
int pp_stub_stats(u32 *addr, long *count, const char **label, int max);
int pp_stub_frame_stats(u32 *addr, long *count, const char **label, int max);
void pp_stub_frame_mark(void);
void pp_stub_stats_reset(void);

/* IPA register-parameter maps of -O3 group-internal ROM functions, used by
 * the validation fallback when a port calls one of them as ROM code. */
void pp_set_ipa_map(u32 addr, const char *map);
/* busy-waits: the ROM spins on a value another thread or the hardware changes (e.g. `beql t9,v0,self`).
 * A port calls pp_spin() once per iteration. The boot kernel sets pp_spin_hook = boot_os_spin, which delivers the
 * next hardware event / lets the other N64 threads run; with no hook (the oracles: a single-threaded ROM side would
 * spin forever too) it faults, so a case that reaches a spin is INVALID instead of hanging. */
extern void (*pp_spin_hook)(void);
void pp_spin(void);
#endif
