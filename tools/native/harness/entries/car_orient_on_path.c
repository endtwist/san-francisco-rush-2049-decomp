/*
 * car_orient_on_path -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "nat_buf.h"
#include "native/nat_host.h"
#include "native/nat_track_b6.h"
#include "dc_road.h"

void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3]);

static PPRet dc_thunk_car_orient_on_path(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    dc_road_tables_load();
    car_orient_on_path((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (f32 (*)[3])nat_ptr(a[3].v.i));
    return r;
}
const PPPortInfo dc_info_car_orient_on_path = { "car_orient_on_path", 0x800C46D0u, "iiii", 'v', 32, dc_thunk_car_orient_on_path, 'g' };