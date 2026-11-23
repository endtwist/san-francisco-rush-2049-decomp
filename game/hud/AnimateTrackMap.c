/*
 * AnimateTrackMap — blit callback that draws the track map texture.
 *
 * Hidden with five or more players or when the map option (0x80156BDCu) is off. Otherwise, when the blit's AnimID bit 16 is clear, it rasterises the street
 * network (points at 0x801407F0, bounds 0x801407B4 / 0x801407D4) into the blit's 64x64 4-bit texture, scaled to the map size.
 *
 * Native: the blit is a Blit record, the texture its info record's image (the thunk hands the texel bytes as a window: a 4-bit buffer of size * size / 2
 * bytes), the route points RoadPointV (nat_track_b6.h, the first map_net of the track's point list). The original's search of the road descriptors for the
 * list that holds point i sat under `i >= map_net` inside a loop that runs while `i < map_net`: it never ran and is not carried over. The map size is
 * kept in the HUD word the original wrote (arr_80116198[5].unk_4), which the callees read.
 *
 * ROM: 0x80109468 (1528 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "hud/blit_native.h"
#include "native/nat_idx.h"
#include "native/nat_buf.h"
#include "native/nat_track_b6.h"
#include "native/nat_road_table.h"
#include "native/types.h"
#include "native/nat.h"

#define ROUTE_PTS_N 816
#define TEXT_TRACKMAP_FOUR 0xA4 /* offset in hud_text of the track map texture name for four players */

s32 pp_AnimateTrackMap(Blit *blt, u8 *texels, const RoadPointV *route_pts);

/* a texel byte of the window: a bound on the buffer the size of the map names */
static u8 *texel(u8 *tex, s32 size, s32 index)
{
    return &tex[nat_idx(index, (u32)(size * size / 2 > 0 ? size * size / 2 : 1))];
}

s32 pp_AnimateTrackMap(Blit *blt, u8 *texels, const RoadPointV *route_pts)
{
    s32 dx;
    s32 dz;
    s32 w;
    s32 h;
    s32 offx;
    s32 offz;
    s32 i;
    s32 x;
    s32 y;
    s32 px;
    s32 pz;
    s32 col;
    s32 size;
    s32 hide;
    s32 t;
    s32 row;
    u8 *cell;

    hide = nplayers >= 5 || unk_80156B88.unk_54 == 0;
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        pp_UpdateBlit(blt);
    }
    if (blt->hide)
        return 1;
    if (!(blt->anim_id & 16))
        return 1;
    if (nplayers == 4)
        pp_RenameBlit(blt, nat_map_n64(&hud_text[TEXT_TRACKMAP_FOUR]), 0);
    size = blt->width;
    arr_80116198[5].unk_4 = size;
    if (blt->anim_id & 16) {
        blt->anim_id = blt->anim_id & 15;
        blt->x = (s16)(map_origin[nat_idx(nplayers - 1, 4)].x - pp_div_s32(size, 2));
        blt->y = (s16)(map_origin[nat_idx(nplayers - 1, 4)].y - pp_div_s32(size, 2));
        pp_UpdateBlit(blt);
    }
    dx = map_max - map_min;
    dz = hud_801407B8.map_max_z - unk_801407D8;
    if (dz < dx) {
        t = size - 8;
        w = t;
        h = pp_div_s32(dz * t, dx);
    } else {
        t = size - 8;
        h = t;
        w = pp_div_s32(dx * t, dz);
    }
    offx = pp_div_s32(size - w - 8, 2) + 4;
    offz = pp_div_s32(size - h - 8, 2) + 4;
    for (pz = 0; pz < size; pz++)
        for (px = 0; px < pp_div_s32(size, 2); px++)
            *texel(texels, size, pp_div_s32(pz * size, 2) + px) = 0;
    for (i = 0; i < map_net; i++) {
        const RoadPointV *p = &route_pts[nat_idx(i, ROUTE_PTS_N)];

        px = pp_div_s32(((s32)p->x - map_min) * w, dx) + offx;
        pz = pp_div_s32(((s32)p->z - unk_801407D8) * h, dz) + offz;
        for (y = pz - 2; y <= pz + 2; y++) {
            for (x = px - 2; x <= px + 2; x++) {
                if (x >= 0 && x < size && y >= 0 && y < size) {
                    col = mirror_b.unk_0_0 == 0 ? size - x - 1 : x;
                    row = pp_div_s32((size - y - 1) * size, 2) + pp_div_s32(col, 2);
                    cell = texel(texels, size, row);
                    if (x <= px - 2 || x >= px + 2 || y <= pz - 2 || y >= pz + 2) {
                        if (col & 1) {
                            if ((*cell & 15) != 14)
                                *cell = (u8)((*cell & 240) | 13);
                        } else {
                            if ((*cell & 240) != 224)
                                *cell = (u8)((*cell & 15) | 208);
                        }
                    } else if (col & 1) {
                        *cell = (u8)((*cell & 240) | 14);
                    } else {
                        *cell = (u8)((*cell & 15) | 224);
                    }
                }
            }
        }
    }
    return 1;
}

PPRet pp_thunk_AnimateTrackMap(const PPArg *a)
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
const PPPortInfo pp_info_AnimateTrackMap = { "AnimateTrackMap", 0x80109468u, "i", 'i', 32, pp_thunk_AnimateTrackMap, 'g' };
