/*
 * mat3_copy — copies nine floats (a 3x3 matrix) from arg0 to arg1.
 *
 * A plain copy of a 3x3 float matrix (nine floats), with no arithmetic. The name does
 * not describe it.
 *
 * ROM: 0x8008D6B0 (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

void mat3_copy(const f32 *src, f32 *dst);

/* mat3_copy @ 0x8008D6B0 */
void mat3_copy(const f32 *src, f32 *dst)
{
    s32 i;
    for (i = 0; i < 9; i++)
        dst[i] = src[i];
}
