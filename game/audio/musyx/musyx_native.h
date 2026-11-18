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
