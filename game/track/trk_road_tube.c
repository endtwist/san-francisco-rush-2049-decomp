/*
 * trk_road_tube — interpolates the surface of a tube or half-pipe road segment.
 *
 * Handles polygons flagged 0x2000. From the segment's geometry it computes the
 * position and a 3x3 frame for a point on the tube, using trk_rot01 and trk_rot12
 * to turn the frame by the angles derived from the point's offset and the
 * segment's skew, with special cases for the ends of the segment.
 *
 * ROM: 0x800AD128 (928 bytes)
 *
 * Native: the segments are a typed parameter (RoadSegV, the thunk gathers them from the loaded road and registers them at their address,
 * as fPathInterp does; the next segment of the last one is the first). The query point is read, the position's height and the frame are
 * written through typed float pointers (the thunk loads the words and stores them back). The poly argument is not used by the original.
 * trk_rot01 and trk_rot12 are the native functions, called directly.
 *
 * dc-direct: 0x800AD090=track/trk_rot01.c, 0x800ACFF8=track/trk_rot12.c
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"

void trk_rot01(f32 sine, f32 cosine, f32 m[3][3]);
void trk_rot12(f32 sine, f32 cosine, f32 m[3][3]);
void trk_road_tube(const RoadSegV *segs, s32 count, u16 idx, const f32 position[3], f32 outPosition[3], f32 outMatrix[9], f32 threshold);

/* trk_road_tube @ 0x800AD128 */
void trk_road_tube(const RoadSegV *segs, s32 count, u16 idx, const f32 position[3], f32 outPosition[3], f32 outMatrix[9], f32 threshold)
{
    const RoadSegV *r0;
    const RoadSegV *r1;
    f32 loc[3];
    f32 height;
    f32 frac;
    f32 dist;
    f32 width;
    f32 x;
    f32 y;
    f32 z;
    f32 len;
    f32 (*mat)[3] = (f32 (*)[3])outMatrix;
    s32 i;

    r0 = &segs[nat_idx(idx, (u32)count)];
    if (idx + 1 < count)
        r1 = r0 + 1;
    else
        r1 = segs;
    for (i = 0; i < 9; i++)
        outMatrix[i] = r0->uvs[i];
    /* trk_seg_local: the point relative to the segment origin, turned by the segment basis */
    {
        f32 d[3];

        d[0] = position[0] - r0->pos[0];
        d[1] = position[1] - r0->pos[1];
        d[2] = position[2] - r0->pos[2];
        loc[0] = (d[0] * r0->uvs[0] + d[1] * r0->uvs[1]) + d[2] * r0->uvs[2];
        loc[1] = (d[0] * r0->uvs[3] + d[1] * r0->uvs[4]) + d[2] * r0->uvs[5];
        loc[2] = (d[0] * r0->uvs[6] + d[1] * r0->uvs[7]) + d[2] * r0->uvs[8];
    }
    frac = r0->skew1;
    z = loc[2];
    if (loc[2] < 0.0f) {
        z = (f32)0;
    } else if (frac < loc[2]) {
        z = frac;
    }
    frac = z / frac;
    width = r0->len0 + (r1->len0 - r0->len0) * frac;
    height = r0->half_width + (r1->half_width - r0->half_width) * frac;
    height = height - width;
    height = height - 2.5f;
    x = loc[0];
    x = x + r0->skew0;
    y = loc[1];
    if (mat[1][1] < 0.0f) {
        trk_rot01(0.0f, -1.0f, mat);
        x = -x;
        y = (height - y) + 5.0f;
    } else {
        y = loc[1] - height;
    }
    if (x < -width) {
        x = x + width;
    } else if (width < x) {
        x = x - width;
    } else {
        if (0.0f < y) {
            outPosition[1] = height - y;
            trk_rot01(0.0f, -1.0f, mat);
        } else {
            outPosition[1] = height + y;
        }
        return;
    }
    dist = sqrtf(x * x + y * y);
    if (dist < 0.01f) {
        outPosition[1] = outPosition[1] + height;
        return;
    }
    outPosition[1] = height - dist;
    if (outPosition[1] < threshold) {
        width = r1->len0 - r0->len0;
        height = ((r1->half_width - r1->len0) - r0->half_width) + r0->len0;
        if (fabsf(height) > 1.0f) {
            z = sqrtf(height * height + r0->skew1 * r0->skew1);
            trk_rot12(-height / z, r0->skew1 / z, mat);
        }
        trk_rot01(-x / dist, -y / dist, mat);
        if (fabsf(width) > 1.0f) {
            width = (fabsf(x) * width) / dist;
            len = sqrtf(width * width + r0->skew1 * r0->skew1);
            trk_rot12(-width / len, r0->skew1 / len, mat);
        }
        if (fabsf(height) > 1.0f) {
            trk_rot12(height / z, r0->skew1 / z, mat);
        }
    }
}

PPRet pp_thunk_trk_road_tube(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 hdr = chase_cam_target ? nat_map_n64(chase_cam_target) : 0;
        s32 count = (s32)nt_get_u16(hdr);
        u32 base = g_segs.table_addr;
        RoadSegV *segs = nt_get_segs(base, count);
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
const PPPortInfo pp_info_trk_road_tube = { "trk_road_tube", 0x800AD128u, "iiiiif", 'v', 32, pp_thunk_trk_road_tube, 'g' };
