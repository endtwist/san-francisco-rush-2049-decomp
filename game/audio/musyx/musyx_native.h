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
 */
#ifndef MUSYX_NATIVE_H
#define MUSYX_NATIVE_H
#include <assert.h>
#include "native/nat.h"

#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#define MX_CHECK(i, a) assert((s32)(i) >= 0 && (s32)(i) < MX_COUNT(a))
#define MX_ADDR(p) nat_map_n64(p)
#define MX_PTR(T, addr) ((T *)nat_map_host(addr))

#endif
