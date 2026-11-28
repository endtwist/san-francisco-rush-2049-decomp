/*
 * n64_thunk_b6.h -- helpers of the registry thunks of conversion batch B6 (round 1).
 *
 * A converted function takes typed host pointers. The recorded call (and an unconverted caller going through the registry) passes
 * an N64 address of a run of words the native state holds as scattered members (a matrix inside a record, a byte stream of a
 * loaded resource). The thunk gathers such a run into a host buffer, calls the native function and writes the changed bytes back
 * through the address map. These helpers are for thunks only; game code never uses them.
 *
 *   nt_get(addr, dst, n)   n bytes at N64 address addr, as the game reads them (big-endian image order), into dst
 *   nt_put(addr, src, n)   write the bytes of src that differ from the state back (word granularity, the rest untouched)
 *   nt_get_f32 / nt_put_f32, nt_get_s16 / nt_put_s16, nt_get_u16, nt_get_u8 / nt_put_u8
 */
#ifndef N64_THUNK_B6_H
#define N64_THUNK_B6_H
#include "pp_rt.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

/* a word as the game reads it: the state for RDRAM, the stack cell for a word of a caller's frame */
static inline u32 nt_word(u32 addr)
{
    if ((addr & 0x1FFFFFFFu) >= 0x800000u)
        return *n64_cell(addr & ~3u);
    return n64_peek_u32(addr & ~3u);
}

static inline void nt_set_word(u32 addr, u32 v)
{
    if ((addr & 0x1FFFFFFFu) >= 0x800000u)
        *n64_cell(addr & ~3u) = v;
    else
        n64_poke_u32(addr & ~3u, v);
}

static inline void nt_get(u32 addr, void *dst, u32 n)
{
    u8 *d = (u8 *)dst;
    u32 i;
    for (i = 0; i < n; i++) {
        u32 a = addr + i;
        d[i] = (u8)(nt_word(a) >> (24 - 8 * (a & 3u)));
    }
}

static inline void nt_put(u32 addr, const void *src, u32 n)
{
    const u8 *s = (const u8 *)src;
    u32 first = addr & ~3u, last = (addr + n + 3u) & ~3u, w;
    for (w = first; w < last; w += 4) {
        u32 old = nt_word(w), cur = old;
        u32 k;
        for (k = 0; k < 4; k++) {
            u32 a = w + k;
            if (a >= addr && a < addr + n) {
                u32 sh = 24 - 8 * k;
                cur = (cur & ~(0xFFu << sh)) | ((u32)s[a - addr] << sh);
            }
        }
        if (cur != old)
            nt_set_word(w, cur);
    }
}

static inline f32 nt_get_f32(u32 addr) { f32 v; u32 b = nt_word(addr); memcpy(&v, &b, 4); return v; }
static inline void nt_put_f32(u32 addr, f32 v) { u32 b; memcpy(&b, &v, 4); nt_set_word(addr, b); }
static inline u8 nt_get_u8(u32 addr) { return (u8)(nt_word(addr) >> (24 - 8 * (addr & 3u))); }
static inline u16 nt_get_u16(u32 addr) { return (u16)((nt_get_u8(addr) << 8) | nt_get_u8(addr + 1)); }
static inline s16 nt_get_s16(u32 addr) { return (s16)nt_get_u16(addr); }
static inline void nt_put_u8(u32 addr, u8 v) { nt_put(addr, &v, 1); }
static inline void nt_put_s16(u32 addr, s16 v) { u8 b[2]; b[0] = (u8)((u16)v >> 8); b[1] = (u8)v; nt_put(addr, b, 2); }
/* n floats from / to consecutive words at addr (a vector or matrix argument; the frame-word marshalling n64_args.h had) */
static inline void n64_ld_f32v(u32 addr, f32 *v, int n) { for (int i = 0; i < n; i++) v[i] = nt_get_f32(addr + 4u * (u32)i); }
static inline void n64_st_f32v(u32 addr, const f32 *v, int n) { for (int i = 0; i < n; i++) nt_put_f32(addr + 4u * (u32)i, v[i]); }

#endif
