/*
 * pp_mem — typed big-endian loads and stores by N64 address (pp_ld_* / pp_st_*, pp_copy, pp_zero, pp_p): test and tool infrastructure.
 *
 * The accessors read and write the RDRAM mirror (gc_rdram) and the shadow stacks, or, once the native state is the game's memory
 * (gc_mem_ops, core.h), the native state's address view. Game code does not include this header: it works on the typed native model.
 * The call registry (pp_registry.c), the shim table, the oracles, the diffcheck harness, the state serializer's tests and the runner's
 * reports (tools/playable/run.c, tools/sbs) include it. The recording builds (PP_TRACE, PP_CALLREC) log every access here.
 *
 * ROM: none (C helper)
 */
#ifndef PP_MEM_H
#define PP_MEM_H
#include "pp_registry.h"
#include "../core/test/rdram_mirror.h"   /* gc_rdram / gc_mem_ops: the image the address accessors read */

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
/* gc_mem_ops (core.h): set once the native state is the game's memory (n64_attach); until then, and in builds that never attach, the mirror */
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

#endif
