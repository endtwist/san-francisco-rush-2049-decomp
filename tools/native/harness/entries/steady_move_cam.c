/*
 * steady_move_cam -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the position and orientation vectors as arrays and the car's profile chain as a fifth parameter that the original read from the
 * state: the entry copies the vectors in and out and builds the chain from the car's player input record.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "native/nat_profile_view.h"

void steady_move_cam(s16 mode, CarData *car, f32 *pos, const f32 *uvs, const ProfileOwner *owner);

static PPRet dc_thunk_steady_move_cam(const PPArg *a)
{
    PPRet r;
    CarData *car = (CarData *)nat_ptr(a[1].v.i);
    f32 pos[3], uvs[9];
    const ProfileOwner *owner = NULL;
    u32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < 3; i++)
        pos[i] = nt_rdf(a[2].v.i + 4 * i);
    for (i = 0; a[3].v.i != 0 && i < 9; i++)
        uvs[i] = nt_rdf(a[3].v.i + 4 * i);
    if (car->pl_input != NULL && car->pl_input->profile != NULL)
        owner = nat_profile_owner_of(car->pl_input->profile);
    steady_move_cam((s16)a[0].v.i, car, pos, a[3].v.i != 0 ? uvs : NULL, owner);
    if (owner != NULL)
        nat_profile_owner_release(owner);
    for (i = 0; i < 3; i++)
        nt_wrf(a[2].v.i + 4 * i, pos[i]);
    return r;
}
const PPPortInfo dc_info_steady_move_cam = { "steady_move_cam", 0x800E95DCu, "iiii", 'v', 32, dc_thunk_steady_move_cam, 'g' };
