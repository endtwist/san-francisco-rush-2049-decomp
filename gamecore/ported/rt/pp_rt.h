/* gamecore/ported/rt/pp_rt.h — runtime for mechanically ported game functions
 * (tools/port/port.py output in gamecore/ported/gen/, docs/058).
 *
 * Model
 *   - Every N64 pointer is a u32 N64 virtual address. Every access to
 *     non-register storage is a typed big-endian load/store on the gamecore
 *     RDRAM mirror (gamecore/core: gc_rdram, 8 MB, exact N64 bytes).
 *   - Mem-resident locals live in a shadow stack frame (PP_FRAME) in a 256 KB
 *     scratch region mapped just above RDRAM (physical 0x00800000..0x0083FFFF),
 *     so a callee that writes through &local sees N64 semantics. The scratch
 *     is never part of gc_rdram (so it is never compared by the oracle).
 *   - Calls to functions outside the generated file go through
 *     pp_call_<ret>(addr, sig, label, n, PPArg...) -> registry (pp_registry.c):
 *     a registered C implementation (hand port adapter > override > generated)
 *     or, for an unported callee, pp_unported_call():
 *       validation build (pp_fallback_rom.c): the ROM code in mipsi;
 *       production build (pp_fallback_stub.c): a LOUD stub (GC_STUB style),
 *       never silently ROM code.
 *
 * Call pp_rt_init() once before running ported code (production: after
 * gc_rdram_init(); validation: after pointing gc_rdram at mipsi_mem).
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

static inline u8 *pp_p(u32 a, u32 n)
{
    u32 p = a & 0x1FFFFFFFu;
    if (__builtin_expect(a >= 0x80000000u && a < 0xC0000000u && p + n <= GC_RDRAM_SIZE && gc_rdram != 0, 1))
        return gc_rdram + p;
    return pp_p_slow(a, n);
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
static inline u16 pp_st_u16(u32 a, u16 v) { u8 *b = pp_p(a, 2); b[0] = (u8)(v >> 8); b[1] = (u8)v; return v; }
static inline s16 pp_st_s16(u32 a, s16 v) { pp_st_u16(a, (u16)v); return v; }
static inline u32 pp_st_u32(u32 a, u32 v) { u8 *b = pp_p(a, 4);
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; return v; }
static inline s32 pp_st_s32(u32 a, s32 v) { pp_st_u32(a, (u32)v); return v; }
static inline u64 pp_st_u64(u32 a, u64 v) { pp_st_u32(a, (u32)(v >> 32)); pp_st_u32(a + 4, (u32)v); return v; }
static inline s64 pp_st_s64(u32 a, s64 v) { pp_st_u64(a, (u64)v); return v; }
static inline f32 pp_st_f32(u32 a, f32 v) { u32 u; memcpy(&u, &v, 4); pp_st_u32(a, u); return v; }
static inline f64 pp_st_f64(u32 a, f64 v) { u64 u; memcpy(&u, &v, 8); pp_st_u64(a, u); return v; }
static inline u32 pp_copy(u32 d, u32 s, u32 n)
{   /* d and s may live in different backing stores (RDRAM / scratch) */
    if (!n) return d;
    u8 *dp = pp_p(d, n), *sp = pp_p(s, n);
    memmove(dp, sp, n);
    return d;
}
static inline void pp_zero(u32 d, u32 n) { if (n) memset(pp_p(d, n), 0, n); }

/* MIPS semantics the host C would otherwise leave undefined.
 * float->int: IDO emits cvt.w.s/d (or trunc.w) under round-to-zero. An
 * out-of-range, infinite or NaN source does NOT give the IEEE 0x7FFFFFFF on the
 * R4300: the FPU raises the unmaskable Unimplemented Operation exception and
 * libultra's __osException stops the faulting thread (panic path ROM
 * 0x8000CEAC, OS_EVENT_FAULT): the game dies. The port does the same: a loud
 * fault (the oracle sees REF and CAND both fault; docs/059 sec. 12).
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
/* Hand-port auto-discovery (docs/059 sec. 12): every gamecore/ported/hand/<key>_adapters.c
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
int pp_hand_count(void);

const PPPortInfo *pp_lookup(u32 addr);            /* dispatch target or NULL */
const PPPortInfo *pp_lookup_generated(u32 addr);  /* gen/override only */
const PPPortInfo *pp_lookup_hand(u32 addr);       /* hand adapter only */
const PPPortInfo *pp_lookup_name(const char *name);

/* Dispatch policy. 1 (default, production): a callee with a C port runs as C.
 * 0 (oracle isolation): every pp_call goes to pp_unported_call (ROM in mipsi),
 * so a REF/CAND diff isolates the function under test.
 * pp_use_hand: 1 (default) hand adapters win over generated code. */
extern int pp_prefer_ports;
extern int pp_use_hand;
extern long pp_port_calls, pp_unported_calls;

/* Fallback for an address with no port (or pp_prefer_ports == 0).
 * pp_fallback_rom.c (validation) / pp_fallback_stub.c (production). */
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);

/* IPA register-parameter maps of -O3 group-internal ROM functions, used by
 * the validation fallback when a port calls one of them as ROM code. */
void pp_set_ipa_map(u32 addr, const char *map);
#endif
