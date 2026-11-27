/*
 * pp_AnimateTrackMap -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The game calls the callback with the blit only and reads the texels through the blit's texture record (an NlTexture of the loaders: `image`, the texel
 * buffer). The case's blit names a record of the image, whose texel pointer is an N64 address: the entry opens a window onto those bytes and puts a texture
 * view with that window as `image` where the blit's `info` is, for the call. The view is taken out again after the call unless the callback replaced `info`.
 * The road tables the callback reads (the point table) are made as road_data_load makes them (dc_road.h).
 */
#include "rom_calls.h"
#include "hud/blit_native.h"
#include "nat_buf.h"
#include "native/loaders/nl_objs.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "dc_road.h"

s32 pp_AnimateTrackMap(Blit *blt);

static PPRet dc_thunk_pp_AnimateTrackMap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    Blit *blt = (Blit *)nat_ptr(a[0].v.i);
    s32 size = blt->width;
    u32 data = blt->info ? nat_peek_u32(nat_map_n64(blt->info) + 24) : 0;
    NatWin win;
    u8 *tex = nat_win_open(&win, data, (u32)(size > 0 && size <= 128 ? size * size / 2 : 1));
    NlTexture view;
    BlitTexture *saved = blt->info;

    dc_road_tables_load();
    memset(&view, 0, sizeof view);
    view.image = tex;
    blt->info = (BlitTexture *)&view;
    r.i = (u32)pp_AnimateTrackMap(blt);
    if (blt->info == (BlitTexture *)&view)
        blt->info = saved;
    nat_win_close(&win);
    return r;
}
const PPPortInfo dc_info_pp_AnimateTrackMap = { "AnimateTrackMap", 0x80109468u, "i", 'i', 32, dc_thunk_pp_AnimateTrackMap, 'g' };
