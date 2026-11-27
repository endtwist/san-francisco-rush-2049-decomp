/*
 * nat_gfx2d.h -- the 2D UI display list as native code sees it: dl_buffers (two buffers of 2400 commands, native/types.h), the write cursor
 * gfx2p (a pointer into them) and the one operation every ui_* function uses, appending a command (what the ported code spelled out as
 * `_g = gfx2p; gfx2p += 8; _g->w0 = ..; _g->w1 = ..`). The audit rule for the cursor (DMA_CACHE_SEG dl_buffer_addr): a native command buffer
 * object, the finished list handed to the renderer as a slice. The original never tested the cursor against the buffer; native code does.
 */
#ifndef NAT_GFX2D_H
#define NAT_GFX2D_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_gbi.h"

#define GFX2D_BUFFER_CMDS 2400                  /* 19200 bytes / 8 */
#define GFX2D_BUFFERS 2

static inline GfxCmd *gfx2d_cursor(void)
{
    GfxCmd *g = (GfxCmd *)gfx2p;
    if (g < dl_buffers || g >= dl_buffers + GFX2D_BUFFERS * GFX2D_BUFFER_CMDS)
        pp_fault("2D display list cursor outside the command buffers", 0);
    return g;
}

/* append one command */
static inline void gfx2d_emit(u32 w0, u32 w1)
{
    GfxCmd *g = gfx2d_cursor();
    g->w0 = w0;
    g->w1 = w1;
    gfx2p = g + 1;
}

/* append one command whose second word is the address of an object (an image or palette the RDP loads from) */
static inline void gfx2d_emit_ptr(u32 w0, const void *target)
{
    GfxCmd *g = gfx2d_cursor();
    g->w0 = w0;
    g->w1 = gfx_address_of(target);
    gfx2p = g + 1;
}

/* the start of command buffer `index` */
static inline GfxCmd *gfx2d_buffer(s32 index)
{
    if (index < 0 || index >= GFX2D_BUFFERS)
        pp_fault("2D display list buffer index", (u32)index);
    return dl_buffers + index * GFX2D_BUFFER_CMDS;
}
#endif
