/*
 * ui_dl_end — closes the 2D display list.
 *
 * Appends the end-of-list word, clears the write cursor (gfx2p) and returns the start of the finished list, the buffer of the current list index (gfx2d_buffer(ui_dl_index)).
 * Returns 0 when no list was open.
 *
 * ROM: 0x800A48C8 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_gfx2d.h"

GfxCmd *pp_ui_dl_end(void);

GfxCmd *pp_ui_dl_end(void)
{
    if (gfx2p == NULL)
        return NULL;
    gfx2d_emit(0xDF000000u, 0);                 /* gSPEndDisplayList */
    gfx2p = NULL;
    return gfx2d_buffer(ui_dl_index);
}

PPRet pp_thunk_ui_dl_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_map_n64(pp_ui_dl_end());
    return r;
}
const PPPortInfo pp_info_ui_dl_end = { "ui_dl_end", 0x800A48C8u, "", 'i', 32, pp_thunk_ui_dl_end, 'g' };
