/*
 * cam_view_follow -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the position, the optional matrix and the result vector are read from the addresses
 * the original took.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);

static PPRet dc_thunk_cam_view_follow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 carpos[3], mat[9], res[3];
    u32 i;

    for (i = 0; i < 3; i++) {
        carpos[i] = nt_rdf(a[1].v.i + 4 * i);
        res[i] = nt_rdf(a[3].v.i + 4 * i);
    }
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    cam_view_follow((const CarData *)n64_ptr(a[0].v.i), carpos, a[2].v.i != 0 ? mat : NULL, res);
    return r;
}
const PPPortInfo dc_info_cam_view_follow = { "cam_view_follow", 0x800E8D50u, "iiii", 'v', 32, dc_thunk_cam_view_follow, 'g' };
