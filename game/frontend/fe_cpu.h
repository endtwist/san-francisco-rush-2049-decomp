/*
 * fe_cpu — register context for the register-level translated front-end functions.
 *
 * FeCpu holds the 32 general registers, 32 FPU registers, HI/LO and the FPU condition flag. Translated functions (fe_t3_gen.c) share one register file across nested
 * calls, because the ROM's static functions do not always preserve callee-saved registers (for example 0x80399394 clobbers $s0). The header declares fe_t3_call (call
 * from translated code to another ROM function), fe_t3_enter (entry from a hand port), fe_t3_find, and the FPU helpers (register access, convert, compare).
 *
 * ROM: none (C helper)
 */
#ifndef FE_CPU_H
#define FE_CPU_H
#include "fe_native.h"
#include <math.h>

typedef struct FeCpu {
    u32 r[32];
    u32 f[32];
    u32 hi, lo;
    int fcc;
} FeCpu;

typedef void (*FeT3Fn)(FeCpu *c);

/* call from T3 code to another ROM function (T3 / T1 native / ext) */
void fe_t3_call(FeCpu *c, u32 addr);
/* T1 -> T3 entry adapter (used by the registry) */
FeRet fe_t3_enter(FeT3Fn fn, const FeCall *call);
FeT3Fn fe_t3_find(u32 addr);
void fe_t3_fatal(u32 pc, const char *why);

static inline f32 fe_cf(const FeCpu *c, int r) { return fe_u2f(c->f[r]); }
static inline void fe_csf(FeCpu *c, int r, f32 v) { c->f[r] = fe_f2u(v); }
static inline double fe_cd(const FeCpu *c, int r)
{
    uint64_t v = ((uint64_t)c->f[r + 1] << 32) | c->f[r]; double d; memcpy(&d, &v, 8); return d;
}
static inline void fe_csd(FeCpu *c, int r, double d)
{
    uint64_t v; memcpy(&v, &d, 8); c->f[r] = (u32)v; c->f[r + 1] = (u32)(v >> 32);
}
static inline s32 fe_cvtw(double x, int mode)
{
    double r = mode == 0 ? nearbyint(x) : mode == 1 ? trunc(x) : mode == 2 ? ceil(x) : floor(x);
    if (r != r || r >= 2147483648.0 || r < -2147483648.0) return 0x7FFFFFFF;
    return (s32)r;
}
static inline int fe_fcmp(double a, double b, int cond)
{
    if (a != a || b != b) return cond & 1;
    return ((cond & 4) && a < b) || ((cond & 2) && a == b);
}

#endif
