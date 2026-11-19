/*
 * nat_args.h -- argument marshalling of the registry thunks of converted functions.
 *
 * A converted function takes native pointers (typed records, local arrays). A registry call (pp_call) still passes N64
 * addresses, and an address that is a word of the caller's emulated frame has no array behind it (the stack is cells, one per
 * word). The thunk of a converted function copies such an operand in, calls the native function on a local, and copies the
 * words back out, so the function itself sees only a native object. A frame word is read and written through its cell; any
 * other word through nat_peek_u32 / nat_poke_u32, which see the member or the image copy.
 */
#ifndef NAT_ARGS_H
#define NAT_ARGS_H
#include "native/nat.h"
#include <string.h>

/* a word of the caller's emulated frame (physical address 0x800000 up) is a cell; every other word is state or image */
static inline int nat_is_frame_word(u32 n64) { return (n64 & 0x1FFFFFFFu) >= 0x800000u; }
static inline u32 nat_ld_u32(u32 n64) { return nat_is_frame_word(n64) ? *nat_cell(n64) : nat_peek_u32(n64); }
static inline void nat_st_u32(u32 n64, u32 w) { if (nat_is_frame_word(n64)) *nat_cell(n64) = w; else nat_poke_u32(n64, w); }
static inline f32 nat_ld_f32(u32 n64) { u32 w = nat_ld_u32(n64); f32 f; memcpy(&f, &w, 4); return f; }
static inline void nat_st_f32(u32 n64, f32 f) { u32 w; memcpy(&w, &f, 4); nat_st_u32(n64, w); }
static inline void nat_ld_f32v(u32 n64, f32 *v, int n) { for (int i = 0; i < n; i++) v[i] = nat_ld_f32(n64 + 4u * (u32)i); }
static inline void nat_st_f32v(u32 n64, const f32 *v, int n) { for (int i = 0; i < n; i++) nat_st_f32(n64 + 4u * (u32)i, v[i]); }

#endif
