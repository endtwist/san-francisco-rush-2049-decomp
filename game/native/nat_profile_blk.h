/*
 * nat_profile_blk.h -- the byte windows of the profile data block (ProfileBlock, the note's image) that the profile_* functions of game/save reach.
 *
 * The block is one contiguous run of the note image from N64 +0 (head, the note header, then opt_sum, the general options' checksum) to +0x810 (the per-car table `cars` ends the struct); the members
 * between them (mode groups, progress regions, race record, car table) have no gap, so a byte range of the image is a byte range of the native struct.
 * pb_at(b, off, len) gives the range [off, off + len) of the image (off is the offset in the note) and faults when it is not inside the struct (the
 * original wrote whatever lay there). Words inside the byte regions are big-endian bytes in the image: pb_get32 / pb_put32.
 */
#ifndef NAT_PROFILE_BLK_H
#define NAT_PROFILE_BLK_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

#define PB_FIRST 0x0u
#define PB_END 0x810u
_Static_assert(sizeof(ProfileBlock) == PB_END - PB_FIRST, "ProfileBlock covers the note image from +0 to +0x810");

static inline u8 *pb_at(ProfileBlock *b, u32 off, u32 len)
{
    if (off < PB_FIRST || off > PB_END || len > PB_END - off) {
        pp_fault("profile block range outside the note image", off);
    }
    return (u8 *)b + (off - PB_FIRST);
}

/* the data block behind a slot's link; a slot without one (the original read through address 0) is a fault */
static inline ProfileBlock *pb_data(const ProfileSlot *s)
{
    if (s->next == NULL || s->next->data == NULL) {
        pp_fault("profile slot has no data block", 0);
    }
    return s->next->data;
}

static inline u32 pb_get32(const u8 *p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

static inline void pb_put32(u8 *p, u32 v)
{
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}

static inline u16 pb_get16(const u8 *p)
{
    return (u16)(((u32)p[0] << 8) | (u32)p[1]);
}

static inline void pb_put16(u8 *p, u16 v)
{
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}

static inline f32 pb_getf(const u8 *p)
{
    u32 w = pb_get32(p);
    f32 f;

    memcpy(&f, &w, sizeof f);
    return f;
}

static inline void pb_putf(u8 *p, f32 f)
{
    u32 w;

    memcpy(&w, &f, sizeof w);
    pb_put32(p, w);
}

/* the N64 address of the slot's note handle (0 for a slot with none), the first argument of pak_note_mark_dirty */
static inline u32 pb_note(const ProfileSlot *s)
{
    return s->note != NULL ? nat_map_n64(s->note) : 0;
}
#endif
