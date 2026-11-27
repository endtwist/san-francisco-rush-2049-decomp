/*
 * nat_gfx3d.h -- the 3D display list of a frame as native code sees it (the counterpart of nat_gfx2d.h for the 2D list).
 *
 * The game keeps two frame blocks (taskrec[0].commands = and taskrec[1].commands =, 72128 bytes each, set by game_late_init): a head of
 * 40128 bytes (matrices: the matrix area starts at +1728, the look-at records at +640) and a command area of 32000 bytes, 4000 commands, that gfx_frame_begin opens
 * and the scene walk fills through the cursor gfxp. A frame block is a native object (FrameDl, two of them), the cursor a GfxCmd pointer into its command area;
 * the finished list reaches the RSP as the block's N64 address (taskrec[i].commands) and the command count. The display list is output to the GPU, not game state:
 * a block is not part of the serialized model. The original never tested the cursor against the block; native code does.
 */
#ifndef NAT_GFX3D_H
#define NAT_GFX3D_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/gu_types.h"
#include "native/nat_gbi.h"

#define GFX3D_MTX_OFFSET 1728u                  /* the matrix area inside a frame block */
#define GFX3D_CMD_OFFSET 40128u                 /* the command area inside a frame block */
#define GFX3D_CMDS 4000                         /* commands of the area: 32000 bytes / 8 */

/* the head of a frame block as the renderer lays it out (the byte layout of the N64 block, no padding): one viewport, one vertex (the view's light
 * direction), the projection and the look-at matrix of each of the four views, the look-at records of the nodes that face the camera, the identity matrix,
 * and the matrices of the scene walk (gfx_frame.mtx_cursor runs through them) */
typedef struct FrameVp { s16 scale[4]; s16 translate[4]; } FrameVp;
typedef struct FrameVtx { s16 ob[3]; u16 flag; s16 tc[2]; u8 color[4]; } FrameVtx;
typedef struct FrameHead {
    FrameVp vp[4];                                  /* +0 */
    FrameVtx vtx[4];                                /* +64 */
    GuMtx proj[4];                                  /* +128 */
    GuMtx look[4];                                  /* +384 */
    GuLookAt la[32];                                /* +640 */
    GuMtx ident;                                    /* +1664 */
    u8 mtx[GFX3D_CMD_OFFSET - GFX3D_MTX_OFFSET];    /* +1728 */
} FrameHead;
_Static_assert(sizeof(FrameVp) == 16 && sizeof(FrameVtx) == 16 && sizeof(FrameHead) == GFX3D_CMD_OFFSET, "frame head layout");

typedef struct FrameDl {
    u8 head[GFX3D_CMD_OFFSET];
    GfxCmd cmds[GFX3D_CMDS];
} FrameDl;

extern FrameDl frame_dl[2];

/* the vertex buffer of each frame (the poly list of render_view writes 16-byte vertices through vtx_cursor; 51200 bytes + 51200 * frame index) */
#define GFX3D_VTX_COUNT 3200
#define GFX3D_VTX_BASE 0x80161498u
#define GFX3D_VTX_BYTES 51200u
extern VtxRec vtx_buffer[2][GFX3D_VTX_COUNT];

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

/* append one command whose second word is the address of an object (NULL: 0): a matrix, a viewport, a sub-list */
static inline void gfx3d_emit_ptr(u32 w0, const void *target)
{
    gfx3d_emit(w0, gfx_address_of(target));
}
#endif
