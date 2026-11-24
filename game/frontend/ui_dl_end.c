/*
 * ui_dl_end — closes the 2D display list.
 *
 * Appends the end-of-list word, clears the write cursor (gfx2p) and returns the start of the finished list, the buffer of the current list index
 * (gfx2d_buffer(ui_dl_index)). Returns NULL when no list was open.
 *
 * ROM: 0x800A48C8 (108 bytes)
 */
#include "native/types.h"
#include "native/nat_gfx2d.h"

GfxCmd *pp_ui_dl_end(void)
{
    if (gfx2p == NULL)
        return NULL;
    gfx2d_emit(0xDF000000u, 0);                 /* gSPEndDisplayList */
    gfx2p = NULL;
    return gfx2d_buffer(ui_dl_index);
}
