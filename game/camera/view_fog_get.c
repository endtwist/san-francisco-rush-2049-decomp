/*
 * view_fog_get — reads a view's fog settings.
 *
 * Copies the fog range (s16 +64 and +66) and the fog RGBA (+68 to +71) of view
 * descriptor 0x8017A510 + i * 72 to six output pointers.
 *
 * ROM: 0x800A7428 (88 bytes)
 */
#include "pp_rt.h"
#include <assert.h>
#include "native/types.h"
#include "native/nat.h"

void view_fog_get(u16 *near_clip, u16 *far_clip, u8 *red, u8 *green, u8 *blue, u8 *alpha, s32 view);

/* view_fog_get @ 0x800A7428 */
void view_fog_get(u16 *near_clip, u16 *far_clip, u8 *red, u8 *green, u8 *blue, u8 *alpha, s32 view)
{
    assert(view >= 0 && view < 4);
    *near_clip = arr_8017A510[view].near_clip;
    *far_clip = arr_8017A510[view].far_clip;
    *red = arr_8017A510[view].red;
    *green = arr_8017A510[view].green;
    *blue = arr_8017A510[view].blue;
    *alpha = arr_8017A510[view].alpha;
}

PPRet pp_thunk_view_fog_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    view_fog_get((u16 *)nat_ptr(a[0].v.i), (u16 *)nat_ptr(a[1].v.i), (u8 *)nat_ptr(a[2].v.i), (u8 *)nat_ptr(a[3].v.i),
                 (u8 *)nat_ptr(a[4].v.i), (u8 *)nat_ptr(a[5].v.i), (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_view_fog_get = { "view_fog_get", 0x800A7428u, "iiiiiii", 'v', 32, pp_thunk_view_fog_get, 'g' };
