/*
 * nat_gfx3d.h -- the 3D display list of a frame as native code sees it (the counterpart of nat_gfx2d.h for the 2D list).
 *
 * The game keeps two frame blocks (taskrec[0].commands = 0x800586D0 and taskrec[1].commands = 0x8006A090, 72128 bytes each, set by game_late_init): a head of
 * 40128 bytes (matrices: the matrix area starts at +1728, the look-at records at +640) and a command area of 32000 bytes, 4000 commands, that gfx_frame_begin opens
 * and the scene walk fills through the cursor gfxp. A frame block is a native object (FrameDl, two of them), the cursor a GfxCmd pointer into its command area;
 * the finished list reaches the RSP as the block's N64 address (taskrec[i].commands) and the command count. The display list is output to the GPU, not game state:
 * a block is not part of the serialized model. The original never tested the cursor against the block; native code does.
 */
#ifndef NAT_GFX3D_H
#define NAT_GFX3D_H
#include "pp_rt.h"
#include "native/types.h"

#define GFX3D_MTX_OFFSET 1728u                  /* the matrix area inside a frame block */
#define GFX3D_CMD_OFFSET 40128u                 /* the command area inside a frame block */
#define GFX3D_CMDS 4000                         /* commands of the area: 32000 bytes / 8 */

typedef struct FrameDl {
    u8 head[GFX3D_CMD_OFFSET];
    GfxCmd cmds[GFX3D_CMDS];
} FrameDl;

extern FrameDl frame_dl[2];

/* append one command at the cursor */
static inline void gfx3d_emit(u32 w0, u32 w1)
{
    GfxCmd *g = gfxp;
    int i;
    int inside = 0;

    for (i = 0; i < 2; i++)
        if (g >= frame_dl[i].cmds && g < frame_dl[i].cmds + GFX3D_CMDS)
            inside = 1;
    if (!inside)
        pp_fault("3D display list cursor outside the frame blocks", 0);
    g->w0 = w0;
    g->w1 = w1;
    gfxp = g + 1;
}
#endif
