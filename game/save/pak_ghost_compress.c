/*
 * pak_ghost_compress — packs a ghost record into a pak save block.
 *
 * arg0 is the ghost record (data buffer at +76, length n at +84, 88-byte
 * header). The three n-byte arrays in the buffer are compacted from a
 * wider stride (computed from the table at 0x80111754, indexed by the
 * byte at 0x8014978C) to stride n, giving 3n bytes, which are
 * checksummed and deflated into a temporary block. The original buffer
 * is freed, and a new pak entry (pak_entry_alloc) receives a block made
 * of the 88-byte header (format byte 0x11, lengths at +60/+64, checksums
 * at +0/+68/+72) followed by the compressed data. The entry's summary
 * fields are copied from the header, the temporary block is freed, the
 * block's size in 256-byte pages is stored through arg1 and the entry is
 * returned. Heap frees run under the 0x80152770 lock.
 *
 * ROM: 0x800CC50C (760 bytes)
 *
 * Native: arg0 is the ghost's GhostHeader (`offset` the sample buffer, `tail` the entry count n). The sample buffer and the packed stream are heap
 * payloads: each is a byte window (nat_win) the typed callees (pp_pak_block_checksum, pp_deflate_mem, memmove / memcpy) work on directly, written
 * back when the function is done with it; the header checksum runs over the header bytes (ghost_header_encode). The result is the PakEntrySlot pak_entry_alloc hands
 * out, with its PakEntry filled in: `image` the GhostHandle of the new block (the handle slot heap_handle_alloc answers, made an object
 * where the entry takes it), then track / hhigh / name / ident_a / ident_b / score copied from the block's player / mode / name / ident_a /
 * ident_b / score. `track_index` indexes the six-entry table track_time_limit (a track beyond it, which read the next words in the original,
 * is a fault). arg1 is the byte that receives the block's size in 256-byte pages.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_ghost.h"
#include "native/nat_thunk.h"
#include "native/nat_stage.h"
u32 pp_heap_alloc_top(Heap *heap, u32 size);
void heap_free(void *payload, s32 tag);
u32 pp_pak_block_checksum(const u8 *data, u32 size);
u32 pp_heap_block_size(const void *payload);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);
u32 pp_deflate_mem(const u8 *next_in, u32 avail_in, u8 *next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel);
PakEntrySlot *pp_pak_entry_alloc(void);

PakEntrySlot *pp_pak_ghost_compress(GhostHeader *arg0, s8 *arg1);

/* the payload of a heap block freed under the heap lock */
static void free_locked(void *payload)
{
    nat_heap_lock_take();
    heap_free(payload, 0);
    nat_heap_lock_give();
}

PakEntrySlot *pp_pak_ghost_compress(GhostHeader *arg0, s8 *arg1)
{
    s32 stride = pp_f2i_s32((f32)(NAT_AT(track_time_limit, track_index) + 1.0e1) * ticks_per_sec);
    u32 count = arg0->tail;                         /* n: the entries of each of the three arrays */
    s32 total = (s32)count * 3;
    u32 span = count * 3u;                          /* the bytes of the sample buffer the two moves reach */
    NatWin sample_win;
    NatWin packed_win;
    NatWin tail_win;
    u8 *samples;
    u8 *packed;
    u32 packed_n64;
    u8 header_bytes[GHOST_HEADER_BYTES];
    s32 samples_sum;
    s32 packed_len;
    PakEntrySlot *slot;
    PakEntry *entry;
    GhostHeader *block;

    if ((u32)stride * 2u + count > span)
        span = (u32)stride * 2u + count;
    samples = nat_win_open(&sample_win, nat_map_n64(arg0->offset), span);   /* the sample buffer: a heap payload */
    memmove(samples + count, samples + (u32)stride, count);
    memmove(samples + (u32)((s32)count * 2), samples + (u32)(stride * 2), count);
    samples_sum = (s32)pp_pak_block_checksum(samples, (u32)total);
    arg0->cleared_36 = 0;
    packed_n64 = pp_heap_alloc_top(NULL, (u32)total);
    packed = nat_win_open(&packed_win, packed_n64, (u32)total);
    packed_len = (s32)pp_deflate_mem(samples, (u32)total, packed, (u32)total, 9, 10, 4);
    nat_win_close(&sample_win);                     /* the moved arrays are written before the buffer is freed */
    free_locked(arg0->offset);
    arg0->offset = NULL;
    slot = pp_pak_entry_alloc();
    entry = ghost_entry(slot);
    memset(entry, 0, sizeof *entry);
    entry->image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, (u32)pp_heap_handle_alloc(NULL, (u32)packed_len + 88u));
    block = ghost_header(entry);
    *block = *arg0;     /* the 88-byte header: every member of GhostHeader */
    block->format = 17;
    block->offset = NULL;
    block->head = 0;
    block->tail = 0;
    block->bytes = (u32)packed_len;
    block->samples_bytes = total;
    ghost_header_encode(block, header_bytes);
    block->checksum = pp_pak_block_checksum(header_bytes + 4, 64);
    block->stream_sum = pp_pak_block_checksum(packed, (u32)packed_len);
    block->samples_sum = (u32)samples_sum;
    memcpy(nat_win_open(&tail_win, nat_map_n64(block) + 88u, (u32)packed_len), packed, (u32)packed_len);   /* the stream behind the header */
    nat_win_close(&tail_win);
    nat_win_close(&packed_win);
    free_locked(nat_map_host(packed_n64));
    entry->track = block->player;
    entry->hhigh = block->mode;
    memcpy(entry->name, block->name, 13);
    entry->ident_a = block->ident_a;
    entry->ident_b = block->ident_b;
    entry->score = block->score;
    *arg1 = (s8)((pp_heap_block_size(entry->image) + 255) >> 8);
    return slot;
}

PPRet pp_thunk_pak_ghost_compress(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s8 pages = 0;
    PakEntrySlot *slot;

    slot = pp_pak_ghost_compress((GhostHeader *)nat_obj_at(NAT_SID_GhostHeader, a[0].v.i), &pages);
    nt_wr8(a[1].v.i, (u8)pages);
    r.i = nat_map_n64(slot);
    return r;
}
const PPPortInfo pp_info_pak_ghost_compress = { "pak_ghost_compress", 0x800CC50Cu, "ii", 'i', 32, pp_thunk_pak_ghost_compress, 'g' };
