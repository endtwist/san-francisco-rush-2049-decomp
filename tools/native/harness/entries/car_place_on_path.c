/*
 * car_place_on_path -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

void car_place_on_path(s16 mode, Car *state, s32 callbackFlag, const RoadPointV *route_pts, const RoadPointV *route_set);
void car_place_on_path_model(s16 mode, Car *state, s32 callbackFlag);

static PPRet dc_thunk_car_place_on_path(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_place_on_path_model((s16)a[0].v.i, (Car *)nat_ptr(a[1].v.i), (s32)a[2].v.i);
    return r;
}
const PPPortInfo dc_info_car_place_on_path = { "car_place_on_path", 0x800C4F68u, "iii", 'v', 32, dc_thunk_car_place_on_path, 'g' };