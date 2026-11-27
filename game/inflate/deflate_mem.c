/*
 * deflate_mem — compresses a memory buffer in one pass.
 *
 * Library: zlib, a one-shot deflate: deflateInit2 without argument checks,
 * deflateReset and lm_init inlined, one deflate_slow pass, then deflateEnd.
 *
 * Takes the input and output buffers with their sizes, the compression level,
 * windowBits and memLevel. Allocates the deflate state, window, prev, head and
 * the symbol buffers from the game heap, sets the match parameters from
 * configuration_table, runs _tr_init and deflate_slow, then frees everything
 * through zcfree. Returns total_out, the compressed size.
 *
 * The stream is a z_stream_s local (the state's `strm` points at it for the call), the state
 * is the internal_state record over the first heap block, and the window, prev (halfwords), head
 * (halfwords) and the shared symbol / pending buffer are the payloads of the other four heap blocks. The buffer is one array as in zlib: pending_buf is its start, d_buf
 * (halfwords) starts lit_bufsize bytes in and l_buf 3 * lit_bufsize bytes in. The window size, the
 * hash size and the symbol buffer size follow windowBits and memLevel (a size beyond the 8 MB heap,
 * a level outside the configuration table, a block the heap cannot give is a fault: the original
 * wrote through whatever the allocator returned).
 *
 *
 * ROM: 0x800AAE68 (804 bytes)
 */
#include <string.h>
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_bounds.h"
#include "deflate_native.h"

void *pp_heap_alloc(Heap *heap, u32 size);
void pp_heap_free_locked(void *block);   /* memory/heap_free_locked.c: heap_free under the heap lock (the block's payload) */

void _tr_init(internal_state *s);
s32 deflate_slow(internal_state *s);
u32 pp_deflate_mem(const u8 *next_in, u32 avail_in, u8 *next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel);

#define DM_HEAP_BYTES 0x800000u     /* a block larger than the 8 MB heap cannot be allocated */
#define DM_STATE_BYTES 5800u        /* the deflate state's block */

/* zlib's free callback: releases the block with heap_free_locked (a record over the payload ends with it) */
static void zcfree(void *ptr)
{
    pp_heap_free_locked(ptr);
}

/* zcalloc for a raw buffer: the payload of a heap block of `size` bytes (the original wrote through whatever the allocator returned) */
static u8 *zbuf_new(u32 size)
{
    if (size > DM_HEAP_BYTES)
        pp_fault("deflate_mem: block beyond the heap", size);
    return (u8 *)pp_heap_alloc(NULL, size);
}

u32 pp_deflate_mem(const u8 *next_in, u32 avail_in, u8 *next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel)
{
    z_stream_s strm;
    internal_state *s;
    u8 *overlay;

    strm.next_in = (void *)next_in;
    strm.avail_in = avail_in;
    strm.next_out = next_out;
    strm.avail_out = avail_out;
    /* zcalloc: the state's heap block (heap_alloc, as the window and buffers), read as the internal_state record over its payload */
    s = (internal_state *)nat_heap_record_reuse(NAT_SID_internal_state, pp_heap_alloc(NULL, DM_STATE_BYTES), nat_structs[NAT_SID_internal_state].n64_size);
    strm.total_in = 0;
    strm.total_out = 0;
    strm.state = s;
    s->strm = &strm;
    s->w_bits = (u32)windowBits;
    s->w_size = (u32)(1 << (s->w_bits & 31));
    s->w_mask = s->w_size - 1;
    s->hash_bits = (u32)(memLevel + 7);
    s->hash_size = (u32)(1 << (s->hash_bits & 31));
    s->hash_mask = s->hash_size - 1;
    s->hash_shift = (s->hash_bits + MIN_MATCH - 1) / MIN_MATCH;
    s->window = zbuf_new(s->w_size * 2u);
    s->prev = zbuf_new(s->w_size * 2u);
    s->head = zbuf_new(s->hash_size * 2u);
    s->lit_bufsize = (u32)(1 << ((memLevel + 6) & 31));
    overlay = zbuf_new(s->lit_bufsize * (2u + 2));
    s->pending_buf = overlay;
    s->d_buf = overlay + (s->lit_bufsize / 2u) * 2u;
    s->l_buf = (u8 *)s->pending_buf + (1 + 2u) * s->lit_bufsize;
    s->level = level;
    s->good_match = NAT_AT(configuration_table, level).good_length;
    s->max_lazy_match = NAT_AT(configuration_table, level).max_lazy;
    s->nice_match = NAT_AT(configuration_table, level).nice_length;
    s->max_chain_length = NAT_AT(configuration_table, level).max_chain;
    s->pending = 0;
    s->pending_out = s->pending_buf;
    _tr_init(s);
    s->window_size = 2 * s->w_size;
    ((u16 *)s->head)[s->hash_size - 1] = 0;
    memset(s->head, 0, (s->hash_size - 1) * 2u);
    s->strstart = 0;
    s->block_start = 0;
    s->lookahead = 0;
    s->prev_length = MIN_MATCH - 1;
    s->match_length = s->prev_length;
    s->match_available = 0;
    s->ins_h = 0;
    deflate_slow(s);
    zcfree(s->pending_buf);
    zcfree(s->head);
    zcfree(s->prev);
    zcfree(s->window);
    zcfree(s);
    return strm.total_out;
}
