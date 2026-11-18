/*
 * musyx_native.h -- helpers shared by the native conversion of game/audio/musyx (included after native/types.h).
 *
 * MX_COUNT is the declared length of a native array of game/native/types.h. MX_CHECK asserts, in builds without NDEBUG,
 * that an index taken from game state lies inside the array: the original wrote below or above its table when the
 * state held a bad value, native code cannot (audit rule PTR_ARITH: bounds checked at the access).
 */
#ifndef MUSYX_NATIVE_H
#define MUSYX_NATIVE_H
#include <assert.h>

#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#define MX_CHECK(i, a) assert((s32)(i) >= 0 && (s32)(i) < MX_COUNT(a))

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
    for (int i = 0; i < mxr_nwin; i++)
        if (n64 >= mxr_win[i].lo && n64 - mxr_win[i].lo < mxr_win[i].size) return mxr_win[i].buf + (n64 - mxr_win[i].lo);
    if ((lo & 0x1FFFFFFFu) + size > 0x800000u) size = 0x800000u - (lo & 0x1FFFFFFFu);
    buf = (u8 *)malloc(size);
    for (u32 o = 0; o < size; o += 4) {
        u32 v = nat_peek_u32(lo + o);
        buf[o] = (u8)(v >> 24); buf[o + 1] = (u8)(v >> 16); buf[o + 2] = (u8)(v >> 8); buf[o + 3] = (u8)v;
    }
    if (mxr_nwin < 32) { mxr_win[mxr_nwin].lo = lo; mxr_win[mxr_nwin].size = size; mxr_win[mxr_nwin].buf = buf; mxr_nwin++; }
    nat_foreign_n64 = mxr_foreign_n64;
    return buf + (n64 - lo);
}

/* an address a callee returned, as a pointer into resource data */
static inline const u8 *mxr_from(u32 n64) { return mxr_ptr(n64); }
#endif
