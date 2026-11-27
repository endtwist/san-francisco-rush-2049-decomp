/*
 * gfx_fill_screen — fills the whole frame buffer with one colour.
 *
 * Appends to the main display list (the cursor gfxp): pipe sync, set-colour-image
 * to the frame buffer being built (taskrec[frameidx]; width from the video
 * mode), set-fill-colour with `color` in both halves, a fill rectangle from
 * (0, 0) to (width-1, height-1) and a final pipe sync.
 *
 * ROM: 0x800F7448 (284 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_gbi.h"

#define G_RDPPIPESYNC 0xE7u
#define G_SETCIMG 0xFFu
#define G_SETFILLCOLOR 0xF7u
#define G_FILLRECT 0xF6u

/* The colour-image word of a frame buffer as the display list carries it: the buffer's physical address (the address word of the RSP,
 * gfx_address_of, without the kernel segment bits). The game's buffers are kernel-segment memory; no buffer (NULL) is the word the library
 * function answers for an unmapped address, -1. */
#define DL_PHYSICAL_MASK 0x1FFFFFFFu
static u32 frame_buffer_word(const void *frame_buffer)
{
    return frame_buffer != NULL ? gfx_address_of(frame_buffer) & DL_PHYSICAL_MASK : 0xFFFFFFFFu;
}

/* appends one command to the main display list */
static void dl_emit(u32 w0, u32 w1)
{
    GfxCmd *g = gfxp;

    g->w0 = w0;
    g->w1 = w1;
    gfxp = g + 1;
}

/* Fills the whole frame buffer with `color` (both halves of the fill word): pipe sync, colour image = the frame buffer being built (RGBA, 16
 * bit, screen width), fill colour, a rectangle over the full screen, pipe sync. */
void gfx_fill_screen(u16 color)
{
    dl_emit(G_RDPPIPESYNC << 24, 0);
    dl_emit((G_SETCIMG << 24) | (0u << 21) | (2u << 19) | ((u32)(video.width - 1) & 0xFFFu),
            frame_buffer_word(NAT_AT(taskrec, frameidx).next_framebuffer));
    dl_emit(G_SETFILLCOLOR << 24, ((u32)color << 16) | color);
    dl_emit((G_FILLRECT << 24) | (((u32)(video.width - 1) & 0x3FFu) << 14) | (((u32)(video.height - 1) & 0x3FFu) << 2), 0);
    dl_emit(G_RDPPIPESYNC << 24, 0);
}
