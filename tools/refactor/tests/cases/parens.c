/* parens pass: precedence-aware removal, readability keeps */
#include "pp_rt.h"

s32 parens(s32 a, s32 b, s32 c, s32 *p)
{
    s32 r;
    (r = (a + b));                   /* statement + assignment RHS */
    r = (a - b) - c;                 /* left operand of same precedence: remove */
    r = a - (b - c);                 /* right operand: keep */
    r = (a + b) * c;                 /* lower precedence child: keep */
    r = a - (-1);                    /* no token pasting: a - -1 */
    r = a-(-1);                      /* a- -1 (a space is inserted) */
    r = (a & b) | c;                 /* bitwise mix: keep for readability */
    r = (a << 2) + (b << 1);         /* shift inside add: lower precedence, keep */
    r = (a + 1) << 2;                /* keep */
    r = ((a * 2)) + 1;               /* double parens and a mult child */
    if ((a = b)) r++;                /* assignment in a condition: keep one level */
    if (((a == b))) r++;             /* condition */
    r = (a < b) && (b < c);          /* comparisons under && */
    r = (a ? b : c);                 /* conditional at statement level */
    r = (a) ? (b) : (c);             /* primaries */
    r = (*p) + (p[1]);               /* unary / postfix */
    r = -(a);
    r = (r);
    return(r);                       /* return(r) -> return r */
}

f32 parens_fp(f32 a, f32 b, f32 c, s32 n)
{
    f32 r = (a + b) + c;             /* float association stays visible */
    r = (a * b) + c;                 /* precedence only: removed */
    r = (n & 1) ? -r : r;            /* bitwise condition: keep */
    r = (n > 1) ? -r : r;            /* comparison condition: removed */
    return r;
}
