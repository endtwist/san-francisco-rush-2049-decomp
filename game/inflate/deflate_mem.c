/*
 * deflate_mem — compresses a memory buffer in one pass.
 *
 * Library: zlib, a one-shot deflate: deflateInit2 without argument checks,
 * deflateReset and lm_init inlined, one deflate_slow pass, then deflateEnd.
 *
 * Takes the input and output buffers with their sizes, the compression level,
 * windowBits and memLevel. Allocates the deflate state, window, prev, head and
 * the symbol buffers from the heap, sets the match parameters from the config
 * table at 0x8011E838, runs _tr_init and deflate_slow, then frees everything
 * through zcfree. Returns total_out, the compressed size.
 *
 * Native: the stream is a z_stream_s local (the state's `strm` points at it for the call), the state is the heap record internal_state
 * of the first heap_alloc, and the window, prev (halfwords), head (halfwords) and the shared symbol / pending buffer are host arrays that
 * stand for the payload of the other four heap blocks (heap_alloc stays a call that answers the block's N64 address, heap_free_locked takes the payload; the
 * address map knows each array as a byte run). The buffer is one array as in zlib: pending_buf is its start, d_buf (halfwords) starts
 * lit_bufsize bytes in and l_buf 3 * lit_bufsize bytes in. The window size, the hash size and the symbol buffer size follow windowBits and
 * memLevel (a size beyond the 8 MB heap, a level outside the config table, a block the heap cannot give is a fault: the original wrote
 * through whatever the allocator returned). `_tr_init` and `deflate_slow` are converted functions called directly; the head clear is a
 * memset of the host array (a registry call under the harness, whose recorded effect lands in the array).
 *
 * dc-direct: 0x800AAB3C=inflate/_tr_init.c, 0x800AA708=inflate/deflate_slow.c, 0x800AA454=inflate/fill_window.c, 0x800AA224=inflate/longest_match.c, 0x800AA028=inflate/_tr_tally.c, 0x800A99C8=inflate/_tr_flush_block.c, 0x800A80D0=inflate/flush_pending.c, 0x800A81FC=inflate/init_block.c, 0x800A9390=inflate/build_tree.c, 0x800A9710=inflate/scan_tree.c, 0x800A8778=inflate/send_tree.c, 0x800A8D9C=inflate/_tr_stored_block.c, 0x800A8284=inflate/compress_block.c, 0x800A8174=inflate/bi_windup.c, 0x800A928C=inflate/pqdownheap.c, 0x800A9054=inflate/gen_bitlen.c, 0x800A8F64=inflate/gen_codes.c
 * dc-inline: 0x80007C68   (memcpy: fill_window and flush_pending copy directly)
 * dc-keep: 8011E838-8011E9E8   (the config table, the extra-bit tables and the static descriptors are ROM constants: the variants keep them valid)
 *
 * ROM: 0x800AAE68 (804 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "deflate_native.h"
#include "deflate_thunk.h"
#include "rom_calls.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_heap_free_locked(void *block);   /* memory/heap_free_locked.c: heap_free under the heap lock (the block's payload) */

void _tr_init(internal_state *s);
s32 deflate_slow(internal_state *s);
static void pp_zcfree(void *ptr);
u32 pp_deflate_mem(const u8 *next_in, u32 avail_in, u8 *next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel);

#define DM_HEAP_BYTES 0x800000u     /* a block larger than the 8 MB heap cannot be allocated */
#define DM_MAX_RUNS 8

/* the payload of a heap block that holds raw bytes: a host array registered at the block's N64 address */
typedef enum { DM_BYTES, DM_HALVES, DM_OVERLAY } DmKind;
typedef struct DmRun {
    u32 n64, size, lit;   /* block address, bytes, lit_bufsize (the overlay's halfword part is [lit, 3 * lit)) */
    DmKind kind;
    u8 *host;
} DmRun;
static DmRun dm_run[DM_MAX_RUNS];

static void dm_release(DmRun *run);

/* zcfree: zlib's free callback; releases the block with heap_free_locked (a buffer's host array goes with it). */
static
void pp_zcfree(void *ptr)
{
    int i;

    pp_heap_free_locked(ptr);
    for (i = 0; i < DM_MAX_RUNS; i++) {
        if (dm_run[i].host == ptr) {
            dm_release(&dm_run[i]);
            return;
        }
    }
}

/* a block from the heap; the original wrote through address 0 when the heap was full */
static u32 zheap_alloc(u32 size)
{
    u32 n64;

    if (size > DM_HEAP_BYTES)
        pp_fault("deflate_mem: block beyond the heap", size);
    n64 = (u32)pp_heap_alloc(NULL, (s32)size);
    if (n64 == 0)
        pp_fault("deflate_mem: heap exhausted", size);
    return n64;
}

/* zcalloc for a raw buffer: the heap block of `size` bytes with a host array for its payload */
static u8 *zbuf_new(u32 size, DmKind kind, u32 lit)
{
    u32 n64 = zheap_alloc(size);
    DmRun *run = NULL;
    int i;

    for (i = 0; i < DM_MAX_RUNS && run == NULL; i++)
        if (dm_run[i].host == NULL)
            run = &dm_run[i];
    if (run == NULL)
        pp_fault("deflate_mem: too many buffers", n64);
    run->n64 = n64;
    run->size = size;
    run->lit = lit;
    run->kind = kind;
    run->host = (u8 *)calloc(1, size ? size : 1);
    nat_foreign_add(n64, size, run->host, size, 0, 0, "deflate buffer");
    (void)0;
    return run->host;
}

static void dm_release(DmRun *run)
{
    nat_foreign_remove(run->host);        /* (a second removal of one already gone is a no-op) */
    free(run->host);
    run->host = NULL;
}

/* pp_deflate_mem: deflateInit2 (no checks), deflateReset, one deflate_slow pass, deflateEnd */
u32 pp_deflate_mem(const u8 *next_in, u32 avail_in, u8 *next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel)
{
    z_stream_s strm;
    internal_state *s;
    u8 *overlay;

    strm.next_in = (void *)next_in;
    strm.avail_in = avail_in;
    strm.next_out = next_out;
    strm.avail_out = avail_out;
    s = (internal_state *)nat_obj_at(NAT_SID_internal_state, zheap_alloc(5800u));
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
    s->window = zbuf_new(s->w_size * 2u, DM_BYTES, 0);
    s->prev = zbuf_new(s->w_size * 2u, DM_HALVES, 0);
    s->head = zbuf_new(s->hash_size * 2u, DM_HALVES, 0);
    s->lit_bufsize = (u32)(1 << ((memLevel + 6) & 31));
    overlay = zbuf_new(s->lit_bufsize * (2u + 2), DM_OVERLAY, s->lit_bufsize);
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
    (void)0;
    deflate_slow(s);
    pp_zcfree(s->pending_buf);
    pp_zcfree(s->head);
    pp_zcfree(s->prev);
    pp_zcfree(s->window);
    pp_zcfree(s);
    nat_obj_free(s);
    return strm.total_out;
}

PPRet pp_thunk_deflate_mem(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    void *in_slot = nat_map_host(a[0].v.i);
    void *out_slot = nat_map_host(a[2].v.i);
    u32 avail_in = a[1].v.i, avail_out = a[3].v.i;
    DflBind in, out;

    if (avail_in > DFL_MAX_BIND)
        avail_in = DFL_MAX_BIND;
    if (avail_out > DFL_MAX_BIND)
        avail_out = DFL_MAX_BIND;
    dfl_bind(&in, &in_slot, avail_in);
    dfl_bind(&out, &out_slot, avail_out);
    r.i = pp_deflate_mem((const u8 *)in_slot, avail_in, (u8 *)out_slot, avail_out, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    dfl_flush(&out);
    dfl_flush(&in);
    return r;
}
const PPPortInfo pp_info_deflate_mem = { "deflate_mem", 0x800AAE68u, "iiiiiii", 'i', 32, pp_thunk_deflate_mem, 'g' };
