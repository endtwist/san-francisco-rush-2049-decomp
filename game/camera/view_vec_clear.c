/*
 * view_vec_clear — clears a view's camera vector.
 *
 * Zeroes the 12-byte vector 0x801526A8[view], which steady_move_cam also writes.
 *
 * ROM: 0x800F8E90 (56 bytes)
 */
#include "pp_rt.h"
#include <assert.h>
#include "native/types.h"
#include "native/nat.h"

void view_vec_clear(s16 view);

/* view_vec_clear @ 0x800F8E90 */
void view_vec_clear(s16 view)
{
    assert(view >= 0 && view < 4);
    vec[view].x = 0.0f;
    vec[view].y = 0.0f;
    vec[view].z = 0.0f;
}

PPRet pp_thunk_view_vec_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    view_vec_clear((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view_vec_clear = { "view_vec_clear", 0x800F8E90u, "i", 'v', 32, pp_thunk_view_vec_clear, 'g' };
