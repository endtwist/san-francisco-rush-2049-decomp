/*
 * dc_g3.h -- harness helpers of the frontend functions of fix round 1, group G3 (dc-pre statements).
 *
 *   dc_frame_blocks   the two display-list frame blocks of nat_gfx3d.h: registered in the address map at the base address taskrec[i].commands holds (so the
 *                     cursors gfxp and gfx_frame.block map back to addresses), and the command words the function appended written back into the image where the
 *                     original wrote them (the block is output, not part of the serialized model).
 */
#ifndef DC_G3_H
#define DC_G3_H
#include "native/nat_thunk.h"
#include "native/nat_gfx3d.h"

extern void (*dc_export_hook)(u8 *rdram);

static u32 dc_fb_base_[2];
static GfxCmd dc_fb_snap_[2][GFX3D_CMDS];

static inline void dc_fb_put_(u8 *rdram, u32 n64, u32 v)
{
    u8 *p = rdram + (n64 & 0x1FFFFFFFu);

    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}

static void dc_fb_export_(u8 *rdram)
{
    unsigned f, i;

    for (f = 0; f < 2; f++) {
        if (dc_fb_base_[f] == 0)
            continue;
        for (i = 0; i < GFX3D_CMDS; i++) {
            u32 a = dc_fb_base_[f] + GFX3D_CMD_OFFSET + 8 * i;

            if (frame_dl[f].cmds[i].w0 != dc_fb_snap_[f][i].w0) dc_fb_put_(rdram, a, frame_dl[f].cmds[i].w0);
            if (frame_dl[f].cmds[i].w1 != dc_fb_snap_[f][i].w1) dc_fb_put_(rdram, a + 4, frame_dl[f].cmds[i].w1);
        }
    }
}

static inline void dc_frame_blocks(void)
{
    unsigned f;

    for (f = 0; f < 2; f++) {
        u32 base = taskrec[f].commands;

        if (base == 0)
            continue;
        dc_fb_base_[f] = base;
        memcpy(dc_fb_snap_[f], frame_dl[f].cmds, sizeof dc_fb_snap_[f]);
        nat_foreign_add(base, (u32)sizeof frame_dl[f], &frame_dl[f], (u32)sizeof frame_dl[f], 0, 0, "frame block");
    }
    dc_export_hook = dc_fb_export_;
}

/* the two vertex buffers of nat_gfx3d.h, registered in the address map at their N64 addresses: ui_frame_draw points vtx_cursor at one, and the export maps the
 * cursor back. The words in them are the poly list's output of the (answered) scene walk: the recorded words are applied to the image, not the model's. */
static inline void dc_vtx_buffers(void)
{
    unsigned f;

    for (f = 0; f < 2; f++)
        nat_foreign_add(GFX3D_VTX_BASE + GFX3D_VTX_BYTES * f, GFX3D_VTX_BYTES, vtx_buffer[f], (u32)sizeof vtx_buffer[f], 0, 0, "dc vertex buffer");
}
#endif
