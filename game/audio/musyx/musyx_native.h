/*
 * musyx_native.h -- helpers shared by the native conversion of game/audio/musyx (included after native/types.h).
 *
 * MX_COUNT is the declared length of a native array of game/native/types.h. MX_CHECK asserts, in builds without NDEBUG,
 * that an index taken from game state lies inside the array: the original wrote below or above its table when the
 * state held a bad value, native code cannot (audit rule PTR_ARITH: bounds checked at the access).
 *
 * MX_ADDR gives the address value of a native object for the state words that still hold pointers as u32 (the model keeps them as
 * u32 words): a pointer is turned into such a word where it is stored, nowhere else.
 *
 * MX_VOICE(i) is voice i of the voice block hw.voice_slots points at (hw_voices_alloc: the block of the model's audio_voices).
 */
#ifndef MUSYX_NATIVE_H
#define MUSYX_NATIVE_H
#include <assert.h>

#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#define MX_CHECK(i, a) assert((s32)(i) >= 0 && (s32)(i) < MX_COUNT(a))
/* a count word of game state that has to be a valid number of entries of the native array (guard, not behaviour) */
#define MX_CHECK_COUNT(n, a) assert((s32)(n) >= 0 && (s32)(n) <= MX_COUNT(a))
#define MX_ADDR(p) nat_map_n64(p)

#define MX_VOICE(index) mx_voice((s32)(index))
static inline AudioState *mx_voice(s32 index)
{
    AudioState *base = hw.voice_slots;
    assert(base == audio_voices);
    assert(index >= 0 && index < MX_COUNT(audio_voices));
    return base + index;
}

/* index of the sequence context a public id names, with the "pending" bit 31 of the id kept; 0xFFFFFFFF when there is none */
static inline u32 mx_seq_private_id(u32 identifier)
{
    s32 i;
    for (i = 0; i < MX_COUNT(seq_contexts); ++i) {
        if (seq_contexts[i].inactiveFC1 == 0 && seq_contexts[i].identifier == (identifier & 0x7FFFFFFFu)) {
            return (identifier & (1u << 31)) | (u32)i;
        }
    }
    return 0xFFFFFFFFu;
}

#endif

/* MusyX resource data (sound groups, sample banks, song data, id lists) is a byte run loaded from the cartridge, big-endian on disk: the code
 * reads it through a `const u8 *` with the helpers below. mxr_ptr gives the callers that still hold an address word (audio_init,
 * music_start) a pointer to the bytes at that address: the resident bytes when the native state is attached, otherwise a private copy of 256 KB
 * from the address. */
#ifndef MUSYX_NATIVE_RES_H
#define MUSYX_NATIVE_RES_H
#include <stdlib.h>
#include "native/nat.h"

static inline u16 mxr_be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static inline u32 mxr_be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

/* An effect descriptor of a sound group's FX table: 12 resource bytes, sorted by key. key u16 at 0, the high half of the macro id u16 at 2, the
 * low and middle bytes of the macro id at 4 and 5, the default volume and pan at 6 and 7, flags at 8, the parameter at 9 (dataInsertFX sets it). */
#define FX_DESC_SIZE 12
static inline u16 fx_desc_key(const u8 *d) { return mxr_be16(d); }
static inline u32 fx_desc_macro_id(const u8 *d) { return (u32)mxr_be16(d + 2) << 16 | (u32)d[5] << 8 | d[4]; }
static inline u8 fx_desc_default_volume(const u8 *d) { return d[6]; }
static inline u8 fx_desc_default_pan(const u8 *d) { return d[7]; }
static inline u8 fx_desc_flags(const u8 *d) { return d[8]; }
static inline u8 *fx_desc_parameter(u8 *d) { return d + 9; }

static inline void mxr_put16(u8 *p, u16 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static inline void mxr_put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

/* A record of a sample directory: 28 resource bytes, sorted by id, the list ended by id 0xFFFF. id u16 at 0, reference count u16 at 2, the
 * sample's offset in its bank u32 at 4, its data address u32 at 8 (set on the first reference), then the sample descriptor at 12: the rate
 * u32, the length (low 24 bits) with the format (top byte) u32 at 16, the loop start u32 at 20 and the loop length u32 at 24. */
#define SDIR_RECORD_SIZE 28
#define SDIR_DESCRIPTOR 12
static inline u16 sdir_id(const u8 *r) { return mxr_be16(r); }
static inline u16 sdir_references(const u8 *r) { return mxr_be16(r + 2); }
static inline void sdir_references_set(u8 *r, u16 v) { mxr_put16(r + 2, v); }
static inline u32 sdir_offset(const u8 *r) { return mxr_be32(r + 4); }
static inline u32 sdir_data(const u8 *r) { return mxr_be32(r + 8); }
static inline void sdir_data_set(u8 *r, u32 v) { mxr_put32(r + 8, v); }
static inline u32 sdir_frequency(const u8 *r) { return mxr_be32(r + 12); }
static inline u32 sdir_length_format(const u8 *r) { return mxr_be32(r + 16); }
static inline u32 sdir_loopstart(const u8 *r) { return mxr_be32(r + 20); }
static inline u32 sdir_looplength(const u8 *r) { return mxr_be32(r + 24); }

/* the windows made so far in this process (one call of a function under test): [lo, lo + size) */
static struct { u32 lo, size; u8 *buf; } mxr_win[32];
static int mxr_nwin;

static inline u32 mxr_foreign_n64(const void *p)
{
    for (int i = 0; i < mxr_nwin; i++)
        if ((const u8 *)p >= mxr_win[i].buf && (const u8 *)p < mxr_win[i].buf + mxr_win[i].size) return mxr_win[i].lo + (u32)((const u8 *)p - mxr_win[i].buf);
    return 0xFFFFFFFFu;
}

static inline const u8 *mxr_ptr(u32 n64)
{
    u32 size = 0x40000, lo = n64 & ~3u;
    u8 *buf;
    if (n64 == 0) return NULL;
    if (nat_is_attached() && (buf = nat_residue(n64, 0x100)) != NULL) return buf;      /* the switch: resource bytes are the residue itself (the words a member or object holds in the next 256 bytes are made current; a 256 KB sync per pointer made every song step slow) */
    for (int i = 0; i < mxr_nwin; i++)
        if (n64 >= mxr_win[i].lo && n64 - mxr_win[i].lo < mxr_win[i].size) return mxr_win[i].buf + (n64 - mxr_win[i].lo);
    if ((lo & 0x1FFFFFFFu) + size > 0x800000u) size = 0x800000u - (lo & 0x1FFFFFFFu);
    buf = (u8 *)malloc(size);
    for (u32 o = 0; o < size; o += 4) {
        u32 v = nat_peek_u32(lo + o);
        buf[o] = (u8)(v >> 24); buf[o + 1] = (u8)(v >> 16); buf[o + 2] = (u8)(v >> 8); buf[o + 3] = (u8)v;
    }
    if (mxr_nwin < 32) { mxr_win[mxr_nwin].lo = lo; mxr_win[mxr_nwin].size = size; mxr_win[mxr_nwin].buf = buf; mxr_nwin++; }
    nat_foreign_hook_add(mxr_foreign_n64);
    return buf + (n64 - lo);
}
#endif
