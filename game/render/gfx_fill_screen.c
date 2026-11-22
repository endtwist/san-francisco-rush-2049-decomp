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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

#define G_RDPPIPESYNC 0xE7u
#define G_SETCIMG 0xFFu
#define G_SETFILLCOLOR 0xF7u
#define G_FILLRECT 0xF6u

void gfx_fill_screen(u16 color);

/* The physical address of a frame buffer word as the display list carries it: a kernel segment address (0x80000000 .. 0xBFFFFFFF) loses its top
 * three bits; any other address would need the TLB, which the game does not use (the library function answers -1). */
static u32 physical_address(u32 virtual_address)
{
    if (virtual_address >= 0x80000000u && virtual_address < 0xC0000000u)
        return virtual_address & 0x1FFFFFFFu;
    return 0xFFFFFFFFu;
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
            physical_address(NAT_AT(taskrec, frameidx).next_framebuffer));
    dl_emit(G_SETFILLCOLOR << 24, ((u32)color << 16) | color);
    dl_emit((G_FILLRECT << 24) | (((u32)(video.width - 1) & 0x3FFu) << 14) | (((u32)(video.height - 1) & 0x3FFu) << 2), 0);
    dl_emit(G_RDPPIPESYNC << 24, 0);
}

PPRet pp_thunk_gfx_fill_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    gfx_fill_screen((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_gfx_fill_screen = { "gfx_fill_screen", 0x800F7448u, "i", 'v', 32, pp_thunk_gfx_fill_screen, 'g' };
