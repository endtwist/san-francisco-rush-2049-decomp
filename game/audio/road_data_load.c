/*
 * road_data_load — parses the road-graph data of a loaded track.
 *
 * With no_hud clear it reads the track blob at track_blob + 812: a 16-byte header copied to the map_net block, the section records (pointer saved
 * in unk_80153E80), a u16 count (the vertex count) followed by the 6-byte point array (pointer in unk_801409E8, also stored in the header), the
 * per-section point pointers (the blob's own section records get the address of their point run at +12), and four lists with an 8-byte header
 * each (copied to routes[], counts to arr_801527D0, data pointers to arr_80153EF8). Either way it ends by calling pp_gate_cross_indices_update(-1),
 * road_graph_link_build, track_bounds_compute and gate_path_lengths_compute.
 *
 * gate_path_lengths_compute (static) walks the checkpoint sections in loop order and sums segment lengths along the route-0 point list (sqrt of the
 * squared s16 deltas divided by a per-segment weight byte times the constant unk_80123DF4), storing the sums as s16 in timer_a and timer_b of each
 * section; it then sets the header's first field to the first section's timer_a plus 10 and adds a share (the timer_b values summed, divided by
 * 30) to it and to the finish section's timer_b. point_next returns the point after one, or the first point of the loop section at the end.
 *
 * ROM: 0x800BAAA0 (696 bytes)
 * ROM: 0x800B93A8 (920 bytes)  gate_path_lengths_compute
 * ROM: 0x800B9338 (112 bytes)  path_point_next
 * Native: the track blob is a loader-owned byte run (plans/native-loaders.md) that keeps its own address words: reads of it go through blob_*
 * (the word the state holds at the address), the two writes per section record through blob_set_word. The address of a blob offset is a u32 only
 * inside this file, where the format stores it; every pointer member of the state gets a typed pointer (a token for an address inside the blob).
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_track_b6.h"
#include "rom_calls.h"
void pp_gate_cross_indices_update(s16 mode);

void pp_road_data_load(void);

/* ---- the blob (bytes of a loader-owned resource) */
static u32 blob_word(u32 addr)
{
    return nat_peek_u32(addr & ~3u);
}

static u16 blob_u16(u32 addr)
{
    return (u16)(blob_word(addr) >> ((2u - (addr & 2u)) * 8u));
}

/* a word at any halfword-aligned address (the lists of the blob follow 6-byte point runs) */
static u32 blob_u32(u32 addr)
{
    return ((u32)blob_u16(addr) << 16) | blob_u16(addr + 2u);
}

static s16 blob_s16(u32 addr)
{
    return (s16)blob_u16(addr);
}

static u8 blob_u8(u32 addr)
{
    return (u8)(blob_word(addr) >> ((3u - (addr & 3u)) * 8u));
}

static void blob_set_word(u32 addr, u32 value)
{
    if (addr & 3u)
        pp_fault("unaligned blob word", addr);
    nat_poke_u32(addr, value);
}

/* the point after `point` on route 0: the next one, or at the end of the route the first point of the loop section */
static s16 point_next(s16 point)
{
    if (point + 1 == route_count(0))
        return cp_first_point(&checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)], 0);
    return (s16)(point + 1);
}

/* the segment from point p to q of route 0 (8-byte records: s16 x, y, z and a weight byte), as the delta vector and the weight byte */
static f32 segment_length(u32 points, s32 p, s32 q, f32 *weight)
{
    f32 dx = (f32)(blob_s16(points + (u32)q * 8u + 0) - blob_s16(points + (u32)p * 8u + 0));
    f32 dy = (f32)(blob_s16(points + (u32)q * 8u + 2) - blob_s16(points + (u32)p * 8u + 2));
    f32 dz = (f32)(blob_s16(points + (u32)q * 8u + 4) - blob_s16(points + (u32)p * 8u + 4));

    *weight = (f32)blob_u8(points + (u32)p * 8u + 6);
    return sqrtf(dz * dz + (dx * dx + dy * dy));
}

static void gate_path_lengths_compute(void)
{
    f32 k = unk_80123DF4;
    s32 pass;
    s32 section;
    s32 sum_section;
    f32 total;

    for (pass = 0; pass < 2; pass++) {
        /* a pass with the arming section 0, or the second pass, goes round the loop once; the first one twice */
        s32 wrapped = cp_hdr.arming_checkpoint == 0 || pass != 0;

        section = pass == 0 ? cp_hdr.arming_checkpoint : cp_hdr.finish_checkpoint;
        for (;;) {
            s32 next = section + 1;
            Checkpoint *cp;
            s32 end_point, p;
            u32 points;
            f32 length = 0.0f, w;

            if (next == cp_hdr.count)
                next = cp_hdr.loop_checkpoint;
            if (next < section)
                end_point = route_count(0);
            else
                end_point = (u16)NAT_AT(checkpoints, next).first_point_24_;
            end_point -= 1;
            cp = &NAT_AT(checkpoints, section);
            p = cp->first_point_24_;
            points = routes[0].points ? nat_map_n64(routes[0].points) : 0;
            while (p < end_point) {
                length = length + segment_length(points, p, p + 1, &w) / (w * k);
                p++;
            }
            {
                f32 tail = segment_length(points, p, point_next((s16)p), &w);

                if (pass == 0)
                    cp->timer_a = (s16)pp_f2i_s32(length + tail / (w * k));
                else
                    cp->timer_b = (s16)pp_f2i_s32(length + tail / (w * k));
            }
            section = next;
            if (next != cp_hdr.finish_checkpoint)
                continue;
            if (!wrapped) {
                wrapped = 1;
                continue;
            }
            break;
        }
    }
    section = cp_hdr.finish_checkpoint;
    cp_hdr.unk_0 = (s16)(checkpoints[0].timer_a + 10);
    total = 0.0f;
    sum_section = section;
    do {
        s32 next = sum_section + 1;

        total = total + (f32)NAT_AT(checkpoints, sum_section).timer_b;
        if (sum_section == cp_hdr.count - 1)
            next = cp_hdr.loop_checkpoint;
        sum_section = next;
    } while (sum_section != section);
    {
        f32 share = total / 3.0e1f;

        cp_hdr.unk_0 = (s16)pp_f2i_s32((f32)cp_hdr.unk_0 + share);
        NAT_AT(checkpoints, section).timer_b = (s16)pp_f2i_s32((f32)NAT_AT(checkpoints, section).timer_b + share);
    }
}

void pp_road_data_load(void)
{
    u32 blob;
    u32 sections;
    u32 points;
    u32 run;
    s32 i, k;

    if (no_hud != 0) {
        gate_path_lengths_compute();
        pp_gate_cross_indices_update(-1);
        road_graph_link_build();
        track_bounds_compute();
        gate_path_lengths_compute();
        return;
    }
    blob = track_blob + 812;
    /* the 16-byte header: the node count, a halfword and the three bytes after the branch count that the model keeps (unk_801407F2), the branch
     * count; the two words at +4 and +12 are not read (the branches pointer is set below) */
    map_net = blob_u16(blob);
    unk_801407F2.unk_0_ = blob_u16(blob + 2);
    road_graph.branch_count = blob_u8(blob + 8);
    for (i = 0; i < 3; i++)
        unk_801407F2.unk_7[i] = blob_u8(blob + 9 + (u32)i);
    unk_80153E80 = blob + 16;
    sections = unk_80153E80 + (u32)road_graph.branch_count * 16u;
    track_801527A4.vertex_count = blob_u16(sections);
    points = sections + 2;
    track_vertex_table = (s16 *)nat_map_host(points);
    run = points + (u32)map_net * 6u;
    route_pts = (RoutePtsBlock *)track_vertex_table;
    if (road_graph.branch_count > 0) {
        road_graph.branches = (RoadBranchTable *)nat_map_host(unk_80153E80);
    } else {
        unk_80153E80 = 0;
        road_graph.branches = NULL;
    }
    for (i = 0; i < road_graph.branch_count; i++) {
        u32 record = (unk_80153E80 + (u32)i * 16u);

        blob_set_word(record + 12, run);
        run += (u32)blob_u16(record + 10) * 6u;
    }
    for (k = 0; k < 4; k++) {
        u32 count;

        routes[k].numPoints = blob_u32(run);   /* the record's other word (+4) is replaced by the points pointer below */
        count = routes[k].numPoints >> 16;
        arr_801527D0[k] = (s16)count;
        arr_80153EF8[k] = run + 8;
        routes[k].points = (NlRoutePt8 *)nat_map_host(run + 8);
        run = run + 8 + count * 8u;
    }
    pp_gate_cross_indices_update(-1);
    road_graph_link_build();
    track_bounds_compute();
    gate_path_lengths_compute();
}

PPRet pp_thunk_road_data_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_road_data_load();
    return r;
}
const PPPortInfo pp_info_road_data_load = { "road_data_load", 0x800BAAA0u, "", 'v', 32, pp_thunk_road_data_load, 'g' };
