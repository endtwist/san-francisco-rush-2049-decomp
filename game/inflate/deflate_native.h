/*
 * deflate_native.h -- the game's zlib 1.0.4 compressor (game/inflate) on the native deflate state.
 *
 * internal_state / ct_data_s / tree_desc_s are the generated records of native/types.h (tools/native/heap_types.spec). The code
 * and length of a tree node share the bytes of its frequency and father (zlib's union): the model has one member for each pair,
 * so a node's `freq` member is also its `code` (ct_code) and its `dad` member its `len` (ct_len).
 */
#ifndef DEFLATE_NATIVE_H
#define DEFLATE_NATIVE_H
#include "native/types.h"

#define LENGTH_CODES 29
#define LITERALS 256
#define L_CODES (LITERALS + 1 + LENGTH_CODES)
#define D_CODES 30
#define BL_CODES 19
#define HEAP_SIZE (2 * L_CODES + 1)
#define END_BLOCK 256

#define ct_code(n) ((n).freq)
#define ct_len(n) ((n).dad)

#endif
