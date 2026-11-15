/* hexfloat pass: shortest decimal with the identical bit pattern */
#include "pp_rt.h"

f32 hexf(f32 x)
{
    f32 a = 0x1.0000000000000p+0f;     /* 1.0f */
    f32 b = 0x0.0p+0f;                 /* 0.0f */
    f32 c = 0x1.99999a0000000p-4f;     /* 0.1f */
    f32 d = 0x1.0000000000000p-149f;   /* smallest float denormal */
    f32 e = 0x1.fffffe0000000p+127f;   /* FLT_MAX */
    f32 g = -0x1.8000000000000p+1f;    /* -3.0f */
    f64 h = 0x1.999999999999ap-4;      /* 0.1 (double) */
    f64 k = 0x1.0000000000001p+0;      /* 1 + 2^-52 */
    f32 m = 0x1.0000010000000p+0f;     /* rounds to 1.0f + ulp?: decided by APFloat */
    f64 n = 0x1.5p+100;                /* large */
    return a + b + c + d + e + g + (f32)h + (f32)k + m + (f32)n + x;
}
