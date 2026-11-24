/*
 * pp_AnimateTrackMap -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "rom_calls.h"
#include "hud/blit_native.h"
#include "native/nat_idx.h"
#include "native/nat_buf.h"
#include "native/nat_track_b6.h"
#include "native/nat_road_table.h"
#include "native/types.h"
#include "native/nat.h"

#define ROUTE_PTS_N 816     /* capacity of the route block's point list (the source file's own) */

s32 pp_AnimateTrackMap(Blit *blt, u8 *texels, const RoadPointV *route_pts);

static PPRet dc_thunk_pp_AnimateTrackMap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    Blit *blt = (Blit *)nat_ptr(a[0].v.i);
    s32 size = blt->width;
    u32 data = blt->info ? nat_peek_u32(nat_map_n64(blt->info) + 24) : 0;
    NatWin win;
    u8 *tex = nat_win_open(&win, data, (u32)(size > 0 && size <= 128 ? size * size / 2 : 1));
    static const RoadPointV no_points[ROUTE_PTS_N];     /* the route block is not loaded: every point reads as zero */
    const RoutePtsBlock *block = nat_route_pts();
    const RoadPointV *rpts = block != NULL ? (const RoadPointV *)block->pts : no_points;

    r.i = (u32)pp_AnimateTrackMap(blt, tex, rpts);
    nat_win_close(&win);
    return r;
}
const PPPortInfo dc_info_pp_AnimateTrackMap = { "AnimateTrackMap", 0x80109468u, "i", 'i', 32, dc_thunk_pp_AnimateTrackMap, 'g' };