/*
 * circle_camera_around_car -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the position and the optional matrix are read from the addresses the original took.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

void circle_camera_around_car(const CarData *object, const f32 *carpos, const f32 *matrix);

static PPRet dc_thunk_circle_camera_around_car(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 carpos[3], mat[9];
    u32 i;

    for (i = 0; i < 3; i++)
        carpos[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    circle_camera_around_car((const CarData *)n64_ptr(a[0].v.i), carpos, a[2].v.i != 0 ? mat : NULL);
    return r;
}
const PPPortInfo dc_info_circle_camera_around_car = { "circle_camera_around_car", 0x800E9E2Cu, "iii", 'v', 32, dc_thunk_circle_camera_around_car, 'g' };
