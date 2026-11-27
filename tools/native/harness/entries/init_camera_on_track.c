/*
 * init_camera_on_track -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "nat_buf.h"
#include "native/nat_track_b6.h"
#include "dc_road.h"

typedef struct Position16V {     /* the source file's own */
    s8 flag;
    f32 position[3];
} Position16V;

void init_camera_on_track(const CarData *object, const Position16V *table, s32 ntable);
void init_camera_on_track_for(const CarData *object);

static PPRet dc_thunk_init_camera_on_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    dc_road_tables_load();
    init_camera_on_track_for((const CarData *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo dc_info_init_camera_on_track = { "init_camera_on_track", 0x800EB690u, "i", 'v', 32, dc_thunk_init_camera_on_track, 'g' };