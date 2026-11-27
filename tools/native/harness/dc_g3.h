/*
 * dc_g3.h -- harness helpers of the frontend functions of fix round 1, group G3 (dc-pre statements).
 *
 *   dc_frame_blocks   the two display-list frame blocks of nat_gfx3d.h: registered in the address map at the base address taskrec[i].commands holds (so the
 *                     cursors gfxp and gfx_frame.block map back to addresses), and the command words the function appended written back into the image where the
 *                     original wrote them (the block is output, not part of the serialized model).
 */
#ifndef DC_G3_H
#define DC_G3_H
#include "../tools/native/harness/nat_ser.h"
#include "nat_thunk.h"
#include "native/nat_gfx3d.h"
#include "dc_vtx_origin.h"

extern void (*dc_export_hook)(u8 *rdram);

static u32 dc_fb_base_[2];
static GfxCmd dc_fb_snap_[2][GFX3D_CMDS];

static inline void dc_fb_put_(u8 *rdram, u32 n64, u32 v)
{
    u8 *p = rdram + (n64 & 0x1FFFFFFFu);

    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}

unsigned dc_native_patched_words(const u32 **words);   /* state_native.c */

/* The command words that changed since the call began are written into the image. A word the native code wrote is a host word; a word an answered callee's
 * recorded effect was applied to holds the recorded bytes in the image's order (the effect is applied byte by byte), so its bytes are copied as they are. */
static void dc_fb_export_(u8 *rdram)
{
    static u8 patched_[2][GFX3D_CMDS * 2];
    const u32 *pw;
    unsigned np = dc_native_patched_words(&pw);
    unsigned f, i;

    memset(patched_, 0, sizeof patched_);
    for (i = 0; i < np; i++)
        for (f = 0; f < 2; f++) {
            u32 lo = (dc_fb_base_[f] + GFX3D_CMD_OFFSET) & 0x1FFFFFFFu;

            if (dc_fb_base_[f] != 0 && pw[i] >= lo && pw[i] - lo < (u32)sizeof frame_dl[f].cmds && !(pw[i] & 3))
                patched_[f][(pw[i] - lo) / 4] = 1;
        }
    for (f = 0; f < 2; f++) {
        if (dc_fb_base_[f] == 0)
            continue;
        for (i = 0; i < GFX3D_CMDS * 2; i++) {
            const u32 *host = &frame_dl[f].cmds[i / 2].w0 + (i & 1);
            const u32 *snap = &dc_fb_snap_[f][i / 2].w0 + (i & 1);
            u32 a = dc_fb_base_[f] + GFX3D_CMD_OFFSET + 4 * i;

            if (*host == *snap)
                continue;
            if (patched_[f][i])
                memcpy(rdram + (a & 0x1FFFFFFFu), host, 4);
            else
                dc_fb_put_(rdram, a, *host);
        }
    }
}

/* the places of the two frame blocks: the command lists game_late_init gives the task records (boot/game_late_init.c FRAME_LIST_A / FRAME_LIST_B); a case of a
 * function that does not read the task records (ui_frame_draw appends at gfxp) has no word of them */
static const u32 dc_fb_origin_[2] = { 0x800586D0u, 0x8006A090u };

static inline void dc_frame_blocks(void)
{
    unsigned f;

    for (f = 0; f < 2; f++) {
        u32 base = taskrec[f].commands != NULL ? nat_map_n64(taskrec[f].commands) : dc_fb_origin_[f];

        dc_fb_base_[f] = base;
        {
            /* the command area starts as the case's words, so that the words the function leaves alone are the entry words and only the ones it writes are
             * written back */
            unsigned i;

            for (i = 0; i < GFX3D_CMDS; i++) {
                frame_dl[f].cmds[i].w0 = nat_peek_u32(base + GFX3D_CMD_OFFSET + 8 * i);
                frame_dl[f].cmds[i].w1 = nat_peek_u32(base + GFX3D_CMD_OFFSET + 8 * i + 4);
            }
        }
        memcpy(dc_fb_snap_[f], frame_dl[f].cmds, sizeof dc_fb_snap_[f]);
        nat_foreign_add(base, (u32)sizeof frame_dl[f], &frame_dl[f], (u32)sizeof frame_dl[f], 0, 0, "frame block");
    }
    /* the cursors into the blocks were imported before the blocks were registered (the state import runs before the dc-pre statements), so they hold the
     * address's place in the residue: they are taken again from their addresses, now inside the blocks */
    for (f = 0; f < 2; f++)
        if (taskrec[f].commands != NULL)
            taskrec[f].commands = (FrameDl *)nat_map_host(nat_map_n64(taskrec[f].commands));   /* the task record names its block */
    if (gfxp != NULL)
        gfxp = (GfxCmd *)nat_map_host(nat_map_n64(gfxp));
    if (gfx_frame.block != NULL)
        gfx_frame.block = (u8 *)nat_map_host(nat_map_n64(gfx_frame.block));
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
