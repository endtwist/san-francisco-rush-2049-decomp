/* anything inside a macro expansion is left alone */
#include "pp_rt.h"

#define LDB(a) ((s32)(pp_ld_s8(((u32)(a)))))
#define ONE 0x1.0000000000000p+0f
#define RMW(a) ({ u32 _t = (a); pp_st_s32(_t, (s32)pp_ld_s32(_t) | 1); })

f32 macros(s32 i)
{
    s32 r = 0;
    if (LDB(0x8011195Cu) != 0) r++;            /* body of a macro: kept */
    if (LDB(((u32)(0x80111960u))) != 0) r++;   /* argument: kept too (expansion) */
    RMW(0x80156944u);
    return ONE + (f32)r;
}
