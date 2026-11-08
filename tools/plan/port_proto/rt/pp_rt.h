/* pp_rt.h — runtime for mechanically ported (port.py) game functions.
 *
 * Model: N64 pointers are u32 N64 virtual addresses; every memory access is a
 * typed big-endian load/store on one flat RDRAM mirror (`pp_mem`, the same
 * byte image as gamecore/core's gc_rdram and as mipsi_mem). Mem-resident
 * locals live in a shadow stack frame inside the mirror (PP_FRAME), so a
 * callee that writes through &local sees N64 semantics. Calls to functions
 * that are not in the same generated file go through pp_call_<ret>(), which
 * dispatches to a registered C port, or (validation builds) runs the ROM code
 * in the mipsi interpreter.
 *
 * In a production gamecore build: pp_mem == gc_rdram (8 MB, plus a scratch
 * area for the shadow stack), and pp_call_* only dispatches to C ports
 * (an unported callee is a loud stub).
 */
#ifndef PP_RT_H
#define PP_RT_H
#include <stdint.h>
#include <string.h>
#include <math.h>

typedef uint8_t u8;  typedef int8_t s8;
typedef uint16_t u16; typedef int16_t s16;
typedef uint32_t u32; typedef int32_t s32;
typedef uint64_t u64; typedef int64_t s64;
typedef float f32;   typedef double f64;

#define PP_MEM_SIZE 0x00840000u     /* 8 MB RDRAM + 256 KB scratch (stacks) */
extern u8 *pp_mem;
extern u32 pp_sp;                   /* shadow stack pointer (N64 address) */
void pp_fault(const char *what, u32 addr);   /* noreturn in practice (longjmp) */

static inline u8 *pp_p(u32 a, u32 n)
{
    u32 p = a & 0x1FFFFFFFu;
    if (a < 0x80000000u || a >= 0xC0000000u || p + n > PP_MEM_SIZE) pp_fault("bad address", a);
    return pp_mem + p;
}
static inline u8  pp_ld_u8 (u32 a) { return *pp_p(a, 1); }
static inline s8  pp_ld_s8 (u32 a) { return (s8)*pp_p(a, 1); }
static inline u16 pp_ld_u16(u32 a) { u8 *b = pp_p(a, 2); return (u16)(b[0] << 8 | b[1]); }
static inline s16 pp_ld_s16(u32 a) { return (s16)pp_ld_u16(a); }
static inline u32 pp_ld_u32(u32 a) { u8 *b = pp_p(a, 4);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static inline s32 pp_ld_s32(u32 a) { return (s32)pp_ld_u32(a); }
static inline u64 pp_ld_u64(u32 a) { return (u64)pp_ld_u32(a) << 32 | pp_ld_u32(a + 4); }
static inline s64 pp_ld_s64(u32 a) { return (s64)pp_ld_u64(a); }
static inline f32 pp_ld_f32(u32 a) { u32 u = pp_ld_u32(a); f32 f; memcpy(&f, &u, 4); return f; }
static inline f64 pp_ld_f64(u32 a) { u64 u = pp_ld_u64(a); f64 f; memcpy(&f, &u, 8); return f; }

/* stores return the stored value (C assignment is an expression) */
static inline u8  pp_st_u8 (u32 a, u8 v)  { *pp_p(a, 1) = v; return v; }
static inline s8  pp_st_s8 (u32 a, s8 v)  { *pp_p(a, 1) = (u8)v; return v; }
static inline u16 pp_st_u16(u32 a, u16 v) { u8 *b = pp_p(a, 2); b[0] = v >> 8; b[1] = (u8)v; return v; }
static inline s16 pp_st_s16(u32 a, s16 v) { pp_st_u16(a, (u16)v); return v; }
static inline u32 pp_st_u32(u32 a, u32 v) { u8 *b = pp_p(a, 4);
    b[0] = v >> 24; b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; return v; }
static inline s32 pp_st_s32(u32 a, s32 v) { pp_st_u32(a, (u32)v); return v; }
static inline u64 pp_st_u64(u32 a, u64 v) { pp_st_u32(a, (u32)(v >> 32)); pp_st_u32(a + 4, (u32)v); return v; }
static inline s64 pp_st_s64(u32 a, s64 v) { pp_st_u64(a, (u64)v); return v; }
static inline f32 pp_st_f32(u32 a, f32 v) { u32 u; memcpy(&u, &v, 4); pp_st_u32(a, u); return v; }
static inline f64 pp_st_f64(u32 a, f64 v) { u64 u; memcpy(&u, &v, 8); pp_st_u64(a, u); return v; }
static inline u32 pp_copy(u32 d, u32 s, u32 n) { memmove(pp_p(d, n), pp_p(s, n), n); return d; }
static inline void pp_zero(u32 d, u32 n) { memset(pp_p(d, n), 0, n); }

/* MIPS semantics the host C would otherwise leave undefined.
 * float->int: IDO emits cvt.w.s/d under round-to-zero; an out-of-range or NaN
 * source raises Invalid, which (exceptions disabled on N64) yields 0x7FFFFFFF.
 * Narrow destinations take the low bits of that word (sh/sb). */
static inline s32 pp_f2i_s32(f64 v) {
    if (!(v > -2147483649.0 && v < 2147483648.0)) return 0x7FFFFFFF;
    return (s32)v; }
static inline s16 pp_f2i_s16(f64 v) { return (s16)pp_f2i_s32(v); }
static inline u16 pp_f2i_u16(f64 v) { return (u16)pp_f2i_s32(v); }
static inline s8  pp_f2i_s8 (f64 v) { return (s8)pp_f2i_s32(v); }
static inline u8  pp_f2i_u8 (f64 v) { return (u8)pp_f2i_s32(v); }
/* IDO's unsigned conversion: values >= 2^31 are biased through cvt.w */
static inline u32 pp_f2i_u32(f64 v) {
    if (v >= 2147483648.0) return (u32)pp_f2i_s32(v - 2147483648.0) ^ 0x80000000u;
    return (u32)pp_f2i_s32(v); }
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

/* shadow stack frame: allocated in the mirror, released at scope exit */
static inline void pp_pop_(u32 *saved) { pp_sp = *saved; }
#define PP_FRAME(fp, size) \
    u32 _pp_saved __attribute__((cleanup(pp_pop_))) = pp_sp; \
    u32 fp = (pp_sp = (pp_sp - (u32)(size)) & ~7u)

/* cross-function calls (o32 argument classes: i=32-bit int/ptr, f=float,
 * d=double, l=64-bit int) */
typedef struct { char k; union { u32 i; f32 f; f64 d; u64 l; } v; } PPArg;
static inline PPArg pp_ai(u32 v) { PPArg a; a.k = 'i'; a.v.i = v; return a; }
static inline PPArg pp_af(f32 v) { PPArg a; a.k = 'f'; a.v.f = v; return a; }
static inline PPArg pp_ad(f64 v) { PPArg a; a.k = 'd'; a.v.d = v; return a; }
static inline PPArg pp_al(u64 v) { PPArg a; a.k = 'l'; a.v.l = v; return a; }
typedef struct { u32 i; u32 i2; f32 f; f64 d; } PPRet;
PPRet pp_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
void  pp_call_v(u32 addr, const char *sig, const char *label, int n, ...);
u32   pp_call_i(u32 addr, const char *sig, const char *label, int n, ...);
f32   pp_call_f(u32 addr, const char *sig, const char *label, int n, ...);
f64   pp_call_d(u32 addr, const char *sig, const char *label, int n, ...);
u64   pp_call_l(u32 addr, const char *sig, const char *label, int n, ...);

/* registry: a C port of the function at `addr` (called with PPArg array) */
typedef PPRet (*pp_thunk)(const PPArg *args);
void pp_register(u32 addr, const char *name, pp_thunk fn);
void pp_set_ipa_map(u32 addr, const char *map);
extern int pp_prefer_ports;
typedef struct { const char *name; u32 addr; const char *sig; char ret; int rbits; pp_thunk fn; } PPPortInfo;          /* 1: callees with a port run as C */
#endif
