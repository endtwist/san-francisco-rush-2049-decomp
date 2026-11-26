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
 * reads it through a `const u8 *` (a byte resource of the slot, nat_res_typed.h) with the helpers below. */
#ifndef MUSYX_NATIVE_RES_H
#define MUSYX_NATIVE_RES_H
#include "native/nat.h"

static inline u16 mxr_be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static inline u32 mxr_be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
#endif
