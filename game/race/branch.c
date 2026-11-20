/*
 * branch — remaps a road position that lies on a branch onto the main road.
 *
 * race_branch_remap is the entry point race_distance_update calls when a car
 * is on a branch. race_branch_map follows the road graph from (node, pos),
 * forward and backward through the branch nodes, recursively, until it reaches
 * the main road (node < 0) or a typed node. The road graph (road_graph.branches, 16-byte
 * RoadBranch records) and the checkpoint header (cp_hdr, checkpoints) are read from the native state.
 * Every road node has at least one point, so the zero-divisor
 * trap the ROM has never happens with the shipped road data.
 *
 * ROM: 0x800D2FA8 (1160 bytes)  race_branch_map
 * ROM: 0x800D3430 (92 bytes)  race_branch_remap
 * Native: the result goes to two words the caller owns (out_node, out_pos: a state member or a cell of the caller's frame). The
 * three road walkers (path_walk_next, path_walk_prev, path_pos_retreat) are converted and take the road descriptors as a gathered view
 * and plain locals: the end state calls them directly, the harness replays the registry calls with the frame words of the original
 * (a 0x20-byte frame: lengths at +0 +4 +8, positions at +0xC +0x14 +0x18, node at +0x10) and reads the results from there.
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/nat_track_b6.h"
#include "native/nat_road_table.h"
#include "rom_calls.h"

#undef race_branch_remap

s32 race_branch_map(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed, s32 depth);
s32 race_branch_remap(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed);
s32 (path_walk_next)(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *dist, s32 depth);
s32 (path_walk_prev)(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 *dist, s32 stop_at_typed, s32 depth);
void (path_pos_retreat)(const RoadView *road, s32 segment, s32 distance, s32 amount, s32 *out_segment, s32 *out_distance);

#define FRAME_SIZE 0x20
#define F(off) NAT_FRAME_ADDR(FRAME_SIZE, off)
#define FRAME_S32(off) ((s32)*nat_cell(F(off)))
#define BRANCHES 1916

static const RoadBranch *branch_at(s32 n)
{
    return &road_graph.branches->b[nat_idx(n, BRANCHES)];
}

static void road_view_free(RoadView *view)
{
    if (view->branch)
        nt_road_free(view);
}

static s32 main_len(void) { return map_net; }

/* start point of the last checkpoint segment */
static s32 last_cp_start(void)
{
    return checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)].node;
}

s32 race_branch_map(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed, s32 depth)
{
    const RoadBranch *r;
    s32 next;
    s32 i;

    if (depth == 0) {
        *out_node = node;
        *out_pos = pos;
    }
    visited[nat_idx(depth, 15)] = node;
    for (i = 0; i < depth; i++)
        if (visited[nat_idx(i, 15)] == node)
            return 0;   /* loop in the graph */

    r = branch_at(node);
    next = r->next;
    if (next == r->prev) {
        /* branch that leaves and rejoins the same node: linear remap */
        s32 a = r->next_pos;
        s32 b = r->prev_pos;
        s32 on;

        if (a < b) {
            s32 span = b - a + 1;

            *out_pos = a + pp_div_s32(pos * span, r->num);
        } else {
            s32 span;
            s32 np;

            if (next != -1)
                return 0;
            /* rejoins the main road across the start line: wrap */
            span = b - last_cp_start() + main_len() - a + 1;
            np = a + pp_div_s32(pos * span, r->num);
            *out_pos = np;
            if (np >= main_len())
                *out_pos = np + last_cp_start() - main_len();
        }
        on = branch_at(node)->next;
        *out_node = on;
        if (on < 0 || (stop_typed && branch_at(on)->type != 0))
            return 1;
        return race_branch_map(on, *out_pos, out_node, out_pos, stop_typed, depth + 1);
    } else {
        /* general branch: both ends located on the main road by the road walkers */
        s32 a_len = 0, a_tot = 0, b_len = 0, a_pos = 0, m_node = 0, m_pos = 0, b_pos = 0;
        s32 ok;
        s32 pa;
        s32 pb;
        s32 al;
        s32 bl;
        s32 tot;
        RoadView view;

        memset(&view, 0, sizeof view);
        if (!NAT_HARNESS())     /* the direct calls take the descriptors as a view; the replayed registry calls need none */
            nt_road_gather(&view, 0, 256);
        NAT_CALL(ok = path_walk_next(node, pos, F(0xC), F(0x0), 0), ok = (path_walk_next)(&view, node, pos, &a_pos, &a_len, 0),
                 a_pos = FRAME_S32(0xC); a_len = FRAME_S32(0x0));
        if (!ok) {
            road_view_free(&view);
            return 0;
        }
        NAT_CALL(ok = path_walk_prev(node, pos, F(0x10), F(0x14), F(0x4), stop_typed, 0),
                 ok = (path_walk_prev)(&view, node, pos, &m_node, &m_pos, &a_tot, stop_typed, 0),
                 m_node = FRAME_S32(0x10); m_pos = FRAME_S32(0x14); a_tot = FRAME_S32(0x4));
        if (!ok) {
            road_view_free(&view);
            return 0;
        }
        NAT_CALL(ok = path_walk_next((u32)m_node, (u32)m_pos, F(0x18), F(0x8), 0), ok = (path_walk_next)(&view, m_node, m_pos, &b_pos, &b_len, 0),
                 b_pos = FRAME_S32(0x18); b_len = FRAME_S32(0x8));
        if (!ok) {
            road_view_free(&view);
            return 0;
        }
        pa = a_pos;
        pb = b_pos;
        if (pb < pa) {
            s32 wrap = pb + main_len() - pa - last_cp_start();

            if (pa - pb < wrap) {
                a_len = a_len + pa - pb;
                a_pos = pb;
            } else {
                b_len = b_len + wrap;
            }
        } else if (pb - pa > pa + main_len() - pb) {
            a_len = a_len + pa + main_len() - pb;
            a_pos = pb;
        } else {
            b_len = b_len + pb - pa;
        }
        al = a_len;
        bl = b_len;
        tot = a_tot + al;
        a_tot = tot;
        NAT_CALL(path_pos_retreat((u32)m_node, (u32)m_pos, bl - pp_div_s32(al * bl, tot), nat_map_n64(out_node), nat_map_n64(out_pos)),
                 (path_pos_retreat)(&view, m_node, m_pos, bl - pp_div_s32(al * bl, tot), out_node, out_pos));
        road_view_free(&view);
        return 1;
    }
}

s32 race_branch_remap(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed)
{
    if (stop_typed && branch_at(node)->type != 0) {
        *out_node = node;
        *out_pos = pos;
        return 1;
    }
    return race_branch_map(node, pos, out_node, out_pos, stop_typed, 0);
}

PPRet pp_thunk_race_branch_remap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    r.i = (u32)race_branch_remap((s32)a[0].v.i, (s32)a[1].v.i, (s32 *)nat_ptr(a[2].v.i), (s32 *)nat_ptr(a[3].v.i), (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_race_branch_remap = { "race_branch_remap", 0x800D3430u, "iiiii", 'i', 32, pp_thunk_race_branch_remap, 'h' };

PPRet pp_thunk_race_branch_map(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    r.i = (u32)race_branch_map((s32)a[0].v.i, (s32)a[1].v.i, (s32 *)nat_ptr(a[2].v.i), (s32 *)nat_ptr(a[3].v.i), (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_race_branch_map = { "race_branch_map", 0x800D2FA8u, "iiiiii", 'i', 32, pp_thunk_race_branch_map, 'h' };
