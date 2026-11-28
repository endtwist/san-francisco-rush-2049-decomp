/*
 * dc_frame_words.h -- the words of the frame outputs (nat_gfx3d.h: the frame blocks frame_dl, the vertex buffers vtx_buffer) as the image holds them.
 *
 * A frame block is typed: its head holds halfwords (the viewports, the light-direction vertices' coordinates, flag and texture coordinates), bytes (the
 * vertices' colour, the look-at lights) and words (the matrices), its command area words. A vertex is four words of halfwords and bytes. These convert one
 * big-endian word of the image to the native members and back; the state module (state_native.c dc_frame_outputs_import / _export) uses them for every
 * word of the blocks and buffers.
 */
#ifndef DC_FRAME_WORDS_H
#define DC_FRAME_WORDS_H
#include <string.h>
#include "native/nat_gfx3d.h"

static inline void dc_frame_head_set(FrameHead *h, u32 off, u32 w)
{
    u8 *p = (u8 *)h + off;

    if (off < 128 && (off < 64 || (off & 15) < 12)) {       /* halfword pairs: the viewports, the vertices' coordinates, flags and texture coordinates */
        u16 hi = (u16)(w >> 16);
        u16 lo = (u16)w;

        memcpy(p, &hi, 2);
        memcpy(p + 2, &lo, 2);
    } else if (off < 128 || (off >= 640 && off < 1664)) {     /* bytes: the vertices' colour, the look-at lights */
        p[0] = (u8)(w >> 24);
        p[1] = (u8)(w >> 16);
        p[2] = (u8)(w >> 8);
        p[3] = (u8)w;
    } else {                                                  /* words: the matrices */
        memcpy(p, &w, 4);
    }
}

static inline u32 dc_frame_head_get(const FrameHead *h, u32 off)
{
    const u8 *p = (const u8 *)h + off;
    u32 w;

    if (off < 128 && (off < 64 || (off & 15) < 12)) {
        u16 hi;
        u16 lo;

        memcpy(&hi, p, 2);
        memcpy(&lo, p + 2, 2);
        return (u32)hi << 16 | lo;
    }
    if (off < 128 || (off >= 640 && off < 1664))
        return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
    memcpy(&w, p, 4);
    return w;
}

/* the word at byte `off` of a frame block */
static inline void dc_frame_word_set(FrameDl *f, u32 off, u32 w)
{
    if (off < GFX3D_CMD_OFFSET)
        dc_frame_head_set((FrameHead *)f->head, off, w);
    else if ((off - GFX3D_CMD_OFFSET) & 4)
        f->cmds[(off - GFX3D_CMD_OFFSET) / 8].w1 = w;
    else
        f->cmds[(off - GFX3D_CMD_OFFSET) / 8].w0 = w;
}

static inline u32 dc_frame_word_get(const FrameDl *f, u32 off)
{
    if (off < GFX3D_CMD_OFFSET)
        return dc_frame_head_get((const FrameHead *)f->head, off);
    return ((off - GFX3D_CMD_OFFSET) & 4) ? f->cmds[(off - GFX3D_CMD_OFFSET) / 8].w1 : f->cmds[(off - GFX3D_CMD_OFFSET) / 8].w0;
}

/* word k (0..3) of a vertex */
static inline void dc_vtx_word_set(VtxRec *v, u32 k, u32 w)
{
    switch (k) {
    case 0: v->ob[0] = (s16)(w >> 16); v->ob[1] = (s16)w; break;
    case 1: v->ob[2] = (s16)(w >> 16); v->flag = (u16)w; break;
    case 2: v->tc[0] = (s16)(w >> 16); v->tc[1] = (s16)w; break;
    default: v->color[0] = (u8)(w >> 24); v->color[1] = (u8)(w >> 16); v->color[2] = (u8)(w >> 8); v->color[3] = (u8)w; break;
    }
}

static inline u32 dc_vtx_word_get(const VtxRec *v, u32 k)
{
    switch (k) {
    case 0: return (u32)(u16)v->ob[0] << 16 | (u16)v->ob[1];
    case 1: return (u32)(u16)v->ob[2] << 16 | v->flag;
    case 2: return (u32)(u16)v->tc[0] << 16 | (u16)v->tc[1];
    default: return (u32)v->color[0] << 24 | (u32)v->color[1] << 16 | (u32)v->color[2] << 8 | v->color[3];
    }
}
#endif
