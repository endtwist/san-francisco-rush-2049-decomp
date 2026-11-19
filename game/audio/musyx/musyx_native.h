/*
 * musyx_native.h -- helpers shared by the native conversion of game/audio/musyx (included after native/types.h).
 *
 * MX_COUNT is the declared length of a native array of game/native/types.h. MX_CHECK asserts, in builds without NDEBUG,
 * that an index taken from game state lies inside the array: the original wrote below or above its table when the
 * state held a bad value, native code cannot (audit rule PTR_ARITH: bounds checked at the access).
 *
 * MX_ADDR / MX_PTR convert between a native object and the N64 address value that the state words still hold (the model keeps
 * pointer words as u32, and the callees that are not converted yet take addresses through pp_call_*): an address word is
 * turned into a typed pointer where it is dereferenced and a pointer into the word that stores it, nowhere else.
 *
 * MX_VOICE(i) is voice i of the voice block hw.voice_slots points at (hw_voices_alloc: the block of the model's audio_voices).
 * MX_STACK_SLOT stands for the address of a slot of the caller's emulated frame that the original passed to a callee which
 * only spills its arguments: the slot has no native counterpart and the value is only ever compared as "a stack address".
 * mx_ld_u32 reads a word of resource data the model has no typed array for (the event arrays of a loaded song): the loader's
 * pointer replaces it at the switch.
 */
#ifndef MUSYX_NATIVE_H
#define MUSYX_NATIVE_H
#include <assert.h>
#include "native/nat.h"

#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#define MX_CHECK(i, a) assert((s32)(i) >= 0 && (s32)(i) < MX_COUNT(a))
/* a count word of game state that has to be a valid number of entries of the native array (guard, not behaviour) */
#define MX_CHECK_COUNT(n, a) assert((s32)(n) >= 0 && (s32)(n) <= MX_COUNT(a))
#define MX_ADDR(p) nat_map_n64(p)
#define MX_PTR(T, addr) ((T *)nat_map_host(addr))
#define MX_STACK_SLOT 0x80800000u

#define MX_VOICE(index) mx_voice((s32)(index))
static inline AudioState *mx_voice(s32 index)
{
    AudioState *base = MX_PTR(AudioState, hw.voice_slots);
    assert(base == audio_voices && index >= 0 && index < MX_COUNT(audio_voices));
    return base + index;
}

static inline u32 mx_ld_u32(u32 addr) { return nat_peek_u32(addr); }

/* index of the sequence context a public id names, with the "pending" bit 31 of the id kept; 0xFFFFFFFF when there is none */
static inline u32 mx_seq_private_id(u32 identifier)
{
    s32 i;
    for (i = 0; i < MX_COUNT(seq_contexts); ++i) {
        if (seq_contexts[i].inactiveFC1 == 0 && seq_contexts[i].identifier == (identifier & 2147483647u)) {
            return (identifier & 2147483648u) | (u32)i;
        }
    }
    return 4294967295u;
}

#endif
