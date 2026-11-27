/*
 * nat_nb.h -- the thunk side of a native function that takes a byte buffer or a vector (strcpy, memcmp, vec3_normalize, ...).
 *
 * The native function itself takes plain C pointers to contiguous storage (`u8 *`, `f32 *`). The registry thunk that tools/native/diffcheck
 * and the oracle suites call gets N64 addresses, and the state those addresses name is not one contiguous object: bytes sit in members
 * of different widths of different globals, and a caller's frame is one cell per word (nat_cell). The thunk therefore copies the bytes
 * or words a call touches into a local buffer, calls the native function on the buffer and copies back what changed. A buffer is also
 * known to the address map (nat_foreign_n64 hook) while it is registered, so a native function that still passes an address on to a
 * function not yet converted (pp_call_*) uses nat_map_n64(pointer) as everywhere else. Nothing here is game logic and none of it
 * exists once the callers pass real pointers.
 */
#ifndef NAT_NB_H
#define NAT_NB_H
#include <stdlib.h>
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

typedef struct NbBuf { const void *p; u32 n64, size; void (*sync)(void *); } NbBuf;
static NbBuf nb_bufs[128];
static int nb_nbufs;
static u32 (*nb_prev_hook)(const void *);
static int nb_hooked;

static inline u32 nb_hook(const void *p)
{
    for (int i = 0; i < nb_nbufs; i++)
        if ((const u8 *)p >= (const u8 *)nb_bufs[i].p && (const u8 *)p < (const u8 *)nb_bufs[i].p + nb_bufs[i].size)
        {
            if (nb_bufs[i].sync) nb_bufs[i].sync((void *)nb_bufs[i].p);   /* the address is going to a callee: it has to see the buffer's words */
            return nb_bufs[i].n64 + (u32)((const u8 *)p - (const u8 *)nb_bufs[i].p);
        }
    return nb_prev_hook ? nb_prev_hook(p) : 0xFFFFFFFFu;
}

static inline void *nb_register(void *b, u32 n64, u32 size)
{
    if (!nb_hooked) { nat_foreign_hook_add(nb_hook); nb_hooked = 1; }
    if (nb_nbufs == 128) pp_fault("nat_buf: too many buffers", n64);
    nb_bufs[nb_nbufs].p = b; nb_bufs[nb_nbufs].n64 = n64; nb_bufs[nb_nbufs].size = size; nb_bufs[nb_nbufs].sync = NULL; nb_nbufs++;
    return b;
}

/* takes the buffer out of the address map without freeing it: a store of the buffer's bytes into the state (nb_store) must not map an address word that names the
 * buffer to a pointer into it, which would dangle once the buffer is freed (a word stored into a pointer member of the model) */
static inline void nb_unregister(void *b)
{
    for (int i = 0; i < nb_nbufs; i++)
        if (nb_bufs[i].p == b) { nb_bufs[i] = nb_bufs[--nb_nbufs]; break; }
}

static inline void nb_free(void *b)
{
    for (int i = 0; i < nb_nbufs; i++)
        if (nb_bufs[i].p == b) { nb_bufs[i] = nb_bufs[--nb_nbufs]; break; }
    free(b);
}

static inline int nb_stack(u32 a) { return (a & 0x1FFFFFFFu) >= NAT_RDRAM_BYTES; }

/* one byte / one word of the state at N64 address a (a cell on the caller's frame, else the member that holds it) */
static inline u32 nb_get_u32(u32 a) { return nb_stack(a) ? *nat_cell(a) : nat_peek_u32(a); }
static inline void nb_put_u32(u32 a, u32 w) { if (nb_stack(a)) *nat_cell(a) = w; else nat_poke_u32(a, w); }

static inline u8 nb_get8(u32 a)
{
    u32 w = nb_stack(a) ? *nat_cell(a & ~3u) : nat_peek_u32(a & ~3u);
    return (u8)(w >> (24 - 8 * (a & 3u)));
}

static inline void nb_put8(u32 a, u8 v)
{
    u32 sh = 24 - 8 * (a & 3u);
    u32 w = nb_get_u32(a & ~3u);
    nb_put_u32(a & ~3u, (w & ~(0xFFu << sh)) | ((u32)v << sh));
}

/* n bytes starting at N64 address a into a registered buffer (nb_free it); `orig` (optional) gets a copy for nb_store */
static inline u8 *nb_load(u32 a, u32 n, u8 **orig)
{
    u8 *b = (u8 *)malloc(n ? n : 1);
    for (u32 i = 0; i < n; i++) b[i] = nb_get8(a + i);
    if (orig) { *orig = (u8 *)malloc(n ? n : 1); for (u32 i = 0; i < n; i++) (*orig)[i] = b[i]; }
    return (u8 *)nb_register(b, a, n ? n : 1);
}

/* write back the bytes of b that differ from orig */
static inline void nb_store(u32 a, const u8 *b, const u8 *orig, u32 n)
{
    for (u32 i = 0; i < n; i++)
        if (b[i] != orig[i]) nb_put8(a + i, b[i]);
}

/* the length of the NUL-terminated string at a (not counting the NUL) */
static inline u32 nb_strlen(u32 a)
{
    u32 n = 0;
    while (nb_get8(a + n) != 0) n++;
    return n;
}

/* n consecutive words at N64 address a as host f32 / u32 values in a registered buffer (nb_free it); `orig` (optional) gets a copy for nb_store_words */
static inline u32 *nb_load_words(u32 a, u32 n, u32 **orig)
{
    u32 *b = (u32 *)malloc(4 * (n ? n : 1));
    for (u32 i = 0; i < n; i++) b[i] = nb_get_u32(a + 4 * i);
    if (orig) { *orig = (u32 *)malloc(4 * (n ? n : 1)); for (u32 i = 0; i < n; i++) (*orig)[i] = b[i]; }
    return (u32 *)nb_register(b, a, 4 * (n ? n : 1));
}
static inline f32 *nb_load_f32(u32 a, u32 n, f32 **orig) { return (f32 *)nb_load_words(a, n, (u32 **)orig); }

/* write back the words of b that differ from orig (bitwise) */
static inline void nb_store_words(u32 a, const void *b, const void *orig, u32 n)
{
    for (u32 i = 0; i < n; i++)
        if (((const u32 *)b)[i] != ((const u32 *)orig)[i]) nb_put_u32(a + 4 * i, ((const u32 *)b)[i]);
}

/* Views: the typed records at the N64 addresses a native function finds in words it reads (the entries a resource table points at). nb_view makes the
 * host copy of n words at address a when the function asks for it (NULL for address 0), registers it for nat_map_n64, and keeps the loaded words;
 * nb_views_end writes the words that changed back to the state and frees every view. A view that overlaps an earlier one is out of the function's
 * domain (the copies would disagree): pp_fault. Once the words are typed pointers the function does not need any of this. */
#define NB_VIEWS 64
static struct { u32 *p, *orig; u32 n64, n; } nb_view_tab[NB_VIEWS];
static int nb_nviews;

static inline void nb_view_drop_oldest(void)
{
    nb_store_words(nb_view_tab[0].n64, nb_view_tab[0].p, nb_view_tab[0].orig, nb_view_tab[0].n);
    nb_free(nb_view_tab[0].p);
    free(nb_view_tab[0].orig);
    for (int k = 1; k < nb_nviews; k++) nb_view_tab[k - 1] = nb_view_tab[k];
    nb_nviews--;
}

static inline void *nb_view(u32 a, u32 nwords)
{
    int i;
    if (a == 0) return NULL;
    if ((a & 3u) != 0) pp_fault("nat_nb: unaligned view", a);
    if (nat_is_attached()) {
        /* the switch: a direct call has no thunk to end the views. The oldest view is written back when the table is full, and views may overlap */
        while (nb_nviews == NB_VIEWS) nb_view_drop_oldest();
    } else {
        for (i = 0; i < nb_nviews; i++)
            if (a < nb_view_tab[i].n64 + 4 * nb_view_tab[i].n && nb_view_tab[i].n64 < a + 4 * nwords) pp_fault("nat_nb: overlapping views", a);
        if (nb_nviews == NB_VIEWS) pp_fault("nat_nb: too many views", a);
    }
    nb_view_tab[nb_nviews].n64 = a; nb_view_tab[nb_nviews].n = nwords;
    nb_view_tab[nb_nviews].p = nb_load_words(a, nwords, &nb_view_tab[nb_nviews].orig);
    return nb_view_tab[nb_nviews++].p;
}

static inline void nb_views_end(void)
{
    while (nb_nviews > 0) {
        nb_nviews--;
        nb_store_words(nb_view_tab[nb_nviews].n64, nb_view_tab[nb_nviews].p, nb_view_tab[nb_nviews].orig, nb_view_tab[nb_nviews].n);
        nb_free(nb_view_tab[nb_nviews].p);
        free(nb_view_tab[nb_nviews].orig);
    }
}

static inline f32 nb_get_f32(u32 a) { u32 w = nb_get_u32(a); f32 f; memcpy(&f, &w, 4); return f; }
static inline void nb_put_f32(u32 a, f32 f) { u32 w; memcpy(&w, &f, 4); nb_put_u32(a, w); }

#endif
