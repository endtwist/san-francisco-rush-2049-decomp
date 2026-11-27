/*
 * trk_road_tube -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "../tools/native/harness/nat_thunk_b6.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_track_b5.h"
#include "../tools/native/harness/dc_road_gather.h"

void trk_road_tube(const RoadSegV *segs, s32 count, u16 idx, const f32 position[3], f32 outPosition[3], f32 outMatrix[9], f32 threshold);

static PPRet dc_thunk_trk_road_tube(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 hdr = chase_cam_target ? nat_map_n64(chase_cam_target) : 0;
        s32 count = (s32)nt_get_u16(hdr);
        u32 base = g_segs.table_addr ? nat_map_n64(g_segs.table_addr) : 0;   /* the case's address of the segment table */
        RoadSegV *segs = dc_get_segs(base, count);
        f32 pos[3], outPos[3], outMat[9];

        nat_ld_f32v(a[2].v.i, pos, 3);
        nat_ld_f32v(a[3].v.i, outPos, 3);
        nat_ld_f32v(a[4].v.i, outMat, 9);
        nat_foreign_add(base, (u32)count * 132u, segs, (u32)count * 132u, 0, 0, "segments");
        trk_road_tube(segs, count, (u16)a[1].v.i, pos, outPos, outMat, a[5].v.f);
        nat_foreign_remove(segs);
        free(segs);
        nat_st_f32v(a[3].v.i, outPos, 3);
        nat_st_f32v(a[4].v.i, outMat, 9);
    }
    return r;
}
const PPPortInfo dc_info_trk_road_tube = { "trk_road_tube", 0x800AD128u, "iiiiif", 'v', 32, dc_thunk_trk_road_tube, 'g' };