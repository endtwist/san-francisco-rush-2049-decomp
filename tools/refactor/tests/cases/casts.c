/* casts pass: removals (no-op under C's rules) and casts that must stay */
#include "pp_rt.h"

typedef long long i64;
s32 sink_s32(s32 v);
u32 sink_u32(u32 v);
f32 sink_f32(f32 v);
int vsink(int n, ...);

s32 casts_remove(s32 i, u16 h, s8 c, u8 b, f32 f)
{
    s32 r = 0;
    if ((((s32)(pp_ld_s8(((u32)(0x8011195Cu))))) != 0)) r++;     /* s8 promotes to int anyway */
    if (((s32)(b)) < ((s32)(h))) r++;                            /* both promote to int */
    r += (s32)c;                                                 /* compound assign: kept (not handled) */
    r = (s32)(h);                                                /* assignment converts to s32 */
    pp_st_s8(((u32)(0x8011195Cu)), ((s8)(0)));                   /* constant 0 fits s8 */
    sink_u32((u32)(5));                                          /* constant fits */
    sink_s32((s32)(b));                                          /* u8 -> s32 preserving, param s32 */
    r = -((s32)(c));                                             /* unary minus promotes */
    r = ((s32)(c)) << 2;                                         /* shift: LHS promoted to int */
    r = 1 << ((s32)(b));                                         /* shift count */
    if (!((s32)(b))) r++;                                        /* truth */
    while (((s32)(h)) && r < 10) r++;                            /* truth */
    {
        f32 g = (f32)(f);                                        /* identity */
        f64 d = (f64)(f) * 2.0;                                  /* f32 -> f64 = the conversion * does */
        r += (s32)(d > (f64)(g));
    }
    return (s32)(r);                                             /* identity */
}

s32 casts_keep(s32 i, u32 u, s8 c, u16 h, f32 f, s32 a, s32 b)
{
    s32 r = 0;
    r += (s32)((u32)(i) * 4u);       /* (u32)i: signedness change: keep */
    r += (s8)(i);                    /* narrowing a non-constant: keep */
    r += (s32)(f);                   /* float -> int: keep */
    r += (s32)((f32)(i) * f);        /* int -> float: keep */
    r += (s32)((i64)a * b);          /* widening that changes the multiplication's type: keep */
    r += (s32)((u32)(c) & u);        /* sign-extension then unsigned: keep */
    r += vsink(1, (s32)(c));         /* variadic argument: keep */
    r += (s32)((u16)(h + 1));        /* truncation of an int: keep */
    r += (s32)(u > (u32)(0));        /* constant 0 cast: removable */
    return r;
}
