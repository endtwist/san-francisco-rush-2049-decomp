/*
 * nat_thunk_buf.h -- thunk-side helpers of the native conversion for a function that works on a plain array of words that a
 * caller owns: a 3x3 matrix, a vector, a quaternion, a table of floats.
 *
 * The converted function itself takes ordinary typed pointers (f32 (*m)[3], const f32 *v); the registry thunk is the only place
 * that sees an N64 address. It cannot hand the function a pointer into the native state, because the native members that
 * hold the words of one array need not be adjacent in the host struct. Instead the thunk reads the words with
 * nat_words_get into a local array, runs the function on the local array, and writes back the words that changed with
 * nat_words_put. A word of the emulated stack (a caller's frame) is read and written through its cell, any other word through
 * the member that holds it (nat_peek_u32 / nat_poke_u32).
 *
 * This file is never used by the function bodies and goes away with the thunks at the switch.
 */
#ifndef NAT_THUNK_BUF_H
#define NAT_THUNK_BUF_H
#include <string.h>
#include "pp_rt.h"
#include "native/nat.h"

#define NAT_THUNK_BUF_WORDS 64u

static inline int nat_thunk_is_stack(u32 n64) { return (n64 & 0x1FFFFFFFu) >= 0x800000u; }

/* nwords words (as the game reads a u32) from N64 address n64 into dst */
static inline void nat_words_get(u32 n64, void *dst, unsigned nwords)
{
    u32 w[NAT_THUNK_BUF_WORDS];
    unsigned i;
    if (nwords > NAT_THUNK_BUF_WORDS)
        pp_fault("nat_words_get: buffer too long", nwords);
    for (i = 0; i < nwords; i++)
        w[i] = nat_thunk_is_stack(n64) ? *nat_cell(n64 + i * 4u) : nat_peek_u32(n64 + i * 4u);
    memcpy(dst, w, nwords * 4u);
}

/* write back the words of src that differ from before (the copy nat_words_get made) */
static inline void nat_words_put(u32 n64, const void *src, const void *before, unsigned nwords)
{
    const u32 *s = (const u32 *)src;
    const u32 *b = (const u32 *)before;
    unsigned i;
    for (i = 0; i < nwords; i++) {
        if (s[i] == b[i])
            continue;
        if (nat_thunk_is_stack(n64))
            *nat_cell(n64 + i * 4u) = s[i];
        else
            nat_poke_u32(n64 + i * 4u, s[i]);
    }
}

/* the same for a run of bytes (the game's big-endian byte order), n64 and nbytes need not be word aligned */
static inline u32 nat_thunk_word(u32 n64)
{
    return nat_thunk_is_stack(n64) ? *nat_cell(n64) : nat_peek_u32(n64);
}

static inline void nat_bytes_get(u32 n64, void *dst, unsigned nbytes)
{
    unsigned char *d = (unsigned char *)dst;
    unsigned i;
    for (i = 0; i < nbytes; i++) {
        u32 a = n64 + i;
        d[i] = (unsigned char)(nat_thunk_word(a & ~3u) >> (24 - 8 * (a & 3u)));
    }
}

static inline void nat_bytes_put(u32 n64, const void *src, const void *before, unsigned nbytes)
{
    const unsigned char *s = (const unsigned char *)src;
    const unsigned char *b = (const unsigned char *)before;
    unsigned i;
    for (i = 0; i < nbytes; i++) {
        u32 a = n64 + i;
        u32 w, sh = 24 - 8 * (a & 3u);
        if (s[i] == b[i])
            continue;
        w = nat_thunk_word(a & ~3u);
        w = (w & ~(0xFFu << sh)) | ((u32)s[i] << sh);
        if (nat_thunk_is_stack(a))
            *nat_cell(a & ~3u) = w;
        else
            nat_poke_u32(a & ~3u, w);
    }
}

/*
 * Aliases, for a function that passes a pointer into such a buffer to a callee that is still a ROM-address call (pp_call_*): the
 * callee takes an N64 address, the buffer has none, and the callee reads and writes the words in the native state, not in the
 * buffer. nat_alias_add makes nat_map_n64 give the N64 address of a pointer into the buffer; nat_alias_flush writes the
 * buffer's changed words to the state (before the call, so the callee sees the function's stores); nat_alias_refresh reads
 * the state back into the buffers (after the call, so the function sees the callee's stores); nat_alias_end flushes and
 * forgets. Once the callee is converted it takes the pointer itself and the function calls it directly.
 */
#define NAT_ALIAS_MAX 8
typedef struct { void *host; unsigned nwords; u32 n64; u32 before[NAT_THUNK_BUF_WORDS]; } NatAlias;
static NatAlias nat_alias_tab[NAT_ALIAS_MAX] __attribute__((unused));
static unsigned nat_alias_n __attribute__((unused));
static u32 (*nat_alias_prev)(const void *) __attribute__((unused));

static inline u32 nat_alias_hook(const void *p)
{
    unsigned i;
    for (i = 0; i < nat_alias_n; i++) {
        const unsigned char *lo = (const unsigned char *)nat_alias_tab[i].host;
        const unsigned char *q = (const unsigned char *)p;
        if (q >= lo && q < lo + nat_alias_tab[i].nwords * 4u)
            return nat_alias_tab[i].n64 + (u32)(q - lo);
    }
    return nat_alias_prev ? nat_alias_prev(p) : 0xFFFFFFFFu;
}

static inline void nat_alias_add(void *host, unsigned nwords, u32 n64)
{
    NatAlias *a;
    if (nat_alias_n == NAT_ALIAS_MAX || nwords > NAT_THUNK_BUF_WORDS)
        pp_fault("nat_alias_add: table full", n64);
    if (nat_alias_n == 0) {
        nat_alias_prev = nat_foreign_n64;
        nat_foreign_n64 = nat_alias_hook;
    }
    a = &nat_alias_tab[nat_alias_n++];
    a->host = host;
    a->nwords = nwords;
    a->n64 = n64;
    memcpy(a->before, host, nwords * 4u);
}

static inline void nat_alias_flush(void)
{
    unsigned i;
    for (i = 0; i < nat_alias_n; i++) {
        NatAlias *a = &nat_alias_tab[i];
        nat_words_put(a->n64, a->host, a->before, a->nwords);
        memcpy(a->before, a->host, a->nwords * 4u);
    }
}

static inline void nat_alias_refresh(void)
{
    unsigned i;
    for (i = 0; i < nat_alias_n; i++) {
        NatAlias *a = &nat_alias_tab[i];
        nat_words_get(a->n64, a->host, a->nwords);
        memcpy(a->before, a->host, a->nwords * 4u);
    }
}

static inline void nat_alias_end(void)
{
    nat_alias_flush();
    nat_alias_n = 0;
    nat_foreign_n64 = nat_alias_prev;
}
#endif
