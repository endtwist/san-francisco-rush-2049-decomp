/*
 * dl_bytes.h -- big-endian access to display-list command buffers of game/render.
 *
 * A display list stays a byte command buffer (output for the GPU, not game state), as in game/native/loaders/nl_dl.c: its words are
 * big-endian, the address words inside it are N64 address words (0x8xxxxxxx or the 24-bit form the relocation leaves) that the
 * renderer resolves (gfx_object_at, native/nat_gbi.h). These are the byte-order helpers.
 */
#ifndef DL_BYTES_H
#define DL_BYTES_H
#include "pp_rt.h"

static inline u32 dl_be16(const u8 *p) { return (u32)((p[0] << 8) | p[1]); }
static inline u32 dl_be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static inline void dl_put16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static inline void dl_put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

/* The address word of a display-list command as the renderer reads it: a word with segment bits (0x0F000000) loses the 0xF0 part of the
 * top byte (the relocation form), a bare 24-bit offset gets the 0x80 segment. */
/* the kernel segment (KSEG0) bit of an address word: a bare 24-bit offset is a place in segment 0 */
#define DL_KSEG0 (1u << 31)

static inline u32 dl_normalize_addr(u32 addr)
{
    if (addr & 0x0F000000u)
        return addr & 0xF0FFFFFFu;
    if (!(addr & 0xFF000000u))
        return addr + DL_KSEG0;
    return addr;
}

#endif
