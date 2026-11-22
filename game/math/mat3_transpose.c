/*
 * mat3_transpose — transposes a 3x3 float matrix in place.
 *
 * Swaps entries (0,1)/(1,0), (0,2)/(2,0) and (1,2)/(2,1).
 *
 * ROM: 0x800C0828 (52 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void mat3_transpose(f32 (*a)[3]);

/* mat3_transpose @ 0x800C0828 */
void mat3_transpose(f32 (*a)[3])
{
    f32 t;
    t = a[0][1];
    a[0][1] = a[1][0];
    a[1][0] = t;
    t = a[0][2];
    a[0][2] = a[2][0];
    a[2][0] = t;
    t = a[1][2];
    a[1][2] = a[2][1];
    a[2][1] = t;
}
