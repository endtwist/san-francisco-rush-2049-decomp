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
/* the N64 address of control input K (0 volume .. 8 reverb) of a voice: the callees that evaluate or extend it still take its address */
#define MX_INPUT_ADDR(voice, k) nat_map_n64(&(voice)->input##k##_controller)

#define MX_VOICE(index) mx_voice((s32)(index))
static inline AudioState *mx_voice(s32 index)
{
    AudioState *base = hw.voice_slots;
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

/* ---- round 1, batch B2: MusyX resource data (sound groups, pools, id lists) and the harness thunks that expose it.
 *
 * The data of a sound group is a byte run loaded from the cart, big-endian on disk: the native code reads it through a `const u8 *`
 * with the explicit helpers below (audit rule PUNNING: formats convert at the boundary). Resource memory is not part of the native
 * state model, so under diffcheck the thunk gives the function a window of the recorded image (mxr_ptr: a private byte copy,
 * big-endian, 256 KB from the address). Pointers into it go back to their N64 address for the calls the function makes
 * (nat_map_n64 through the nat_foreign_n64 hook), and an address a callee returned comes back as a pointer (mxr_from). At the
 * switch the windows and the hook go away with the thunks: the loaders hand out the pointers and callees return them. */
#ifndef MUSYX_NATIVE_RES_H
#define MUSYX_NATIVE_RES_H
#include <stdlib.h>
#include "native/nat.h"

static inline u16 mxr_be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static inline u32 mxr_be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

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

/* a pointer member that points into resource data: the import made it a token or a pointer to a placeholder member (resource memory
 * is not in the model); the window gives the function something to read through, export maps it back through the foreign hook */
static inline void mxr_fix(void **member)
{
    if (*member != NULL) *member = (void *)mxr_ptr(nat_map_n64(*member));
}

/* every pointer of a sequence context that points into song data: the streams of the 64 tracks and of the pattern lists, the sequence itself */
static inline void mxr_fix_context(SequenceContext *c)
{
    for (int i = 0; i < 64; i++) {
        mxr_fix(&c->track_events[i]);
        mxr_fix(&c->track_pitch_stream[i]);
        mxr_fix(&c->track_mod_stream[i]);
        mxr_fix(&c->list_start[i]);
        mxr_fix(&c->list_cursor[i]);
    }
    mxr_fix(&c->sequence_data);
}

/* an address a callee returned, as a pointer into resource data */
static inline const u8 *mxr_from(u32 n64) { return mxr_ptr(n64); }
#endif

/* ---- round 1, batch B2: an in/out word for a callee that still takes the address of one.
 *
 * sndConvertMs and hwInit read a word through the address they are given and write the converted value back to it; the end state
 * passes `u32 *` and the callee changes with it. Until then the word is a cell of the emulated stack at the slot the original
 * function used for it (the top word of its frame, 8 bytes below the stack pointer the function was entered with): the callee's
 * recorded write lands in the cell (nat_patch_words) and the function reads the result from there. Native code owns no other
 * use of the emulated stack. At the switch this helper goes away with the callees' new signatures (a plain `u32` local). */
#ifndef MUSYX_NATIVE_SLOT_H
#define MUSYX_NATIVE_SLOT_H
static inline u32 *mxl_slot(void) { return nat_cell((pp_sp - 8u) & ~7u); }
#endif
