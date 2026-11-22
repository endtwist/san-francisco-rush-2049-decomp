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
 * Native: arg0 is the ghost's GhostHeader (`offset` the sample buffer, `tail` the entry count n; the buffer bytes are no state members and
 * are moved, checksummed and deflated by the registry callees on their N64 addresses). The result is the PakEntrySlot pak_entry_alloc hands
 * out, with its PakEntry filled in: `image` the GhostHandle of the new block (the handle slot heap_handle_alloc answers, made an object
 * where the entry takes it), then track / hhigh / name / ident_a / ident_b / score copied from the block's player / mode / name / ident_a /
 * ident_b / score. `track_index` indexes the six-entry table arr_80111754 (a track beyond it, which read the next words in the original,
 * is a fault). arg1 is the byte that receives the block's size in 256-byte pages. The call that copies the 13 name bytes is the ROM's
 * four-register memcpy call: the fourth argument is the handle left in a3, kept so the call log is the ROM's.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_ghost.h"
#include "native/nat_thunk.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
u32 pp_heap_block_size(u32 address);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);

PakEntrySlot *pp_pak_ghost_compress(GhostHeader *arg0, s8 *arg1);

PakEntrySlot *pp_pak_ghost_compress(GhostHeader *arg0, s8 *arg1)
{
    s32 stride = pp_f2i_s32((f32)(NAT_AT(arr_80111754, track_index) + 1.0e1) * ticks_per_sec);
    u32 samples = nat_map_n64(arg0->offset);
    s32 total;
    s32 samples_sum;
    u32 packed;
    s32 packed_len;
    PakEntrySlot *slot;
    PakEntry *entry;
    GhostHeader *block;

    rom_memmove(samples + (u32)arg0->tail, samples + (u32)stride, (u32)arg0->tail);
    samples = nat_map_n64(arg0->offset);
    rom_memmove(samples + (u32)((s32)arg0->tail * 2), samples + (u32)(stride * 2), (u32)arg0->tail);
    total = (s32)arg0->tail * 3;
    samples_sum = pak_block_checksum(samples, total);
    arg0->cleared_36 = 0;
    packed = (u32)heap_alloc_top(0, total);
    packed_len = deflate_mem(samples, total, packed, total, 9, 10, 4);
    rom_osRecvMesg(0x80152770u, 0, 1);
    heap_free(nat_map_n64(arg0->offset), 0);
    rom_osSendMesg(0x80152770u, 0, 0);
    arg0->offset = NULL;
    slot = (PakEntrySlot *)nat_map_host((u32)pak_entry_alloc());
    entry = ghost_entry(slot);
    rom_memset(nat_map_n64(entry), 0, 44);
    entry->image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, (u32)pp_heap_handle_alloc(NULL, packed_len + 88));
    block = ghost_header(entry);
    rom_memcpy(nat_map_n64(block), nat_map_n64(arg0), 88);
    block->format = 17;
    block->offset = NULL;
    block->head = 0;
    block->tail = 0;
    block->bytes = (u32)packed_len;
    block->samples_bytes = total;
    block->checksum = (u32)pak_block_checksum(nat_map_n64(block) + 4u, 64);
    block->stream_sum = (u32)pak_block_checksum(packed, packed_len);
    block->samples_sum = (u32)samples_sum;
    rom_memcpy(nat_map_n64(block) + 88u, packed, (u32)packed_len);
    rom_osRecvMesg(0x80152770u, 0, 1);
    heap_free(packed, 0);
    rom_osSendMesg(0x80152770u, 0, 0);
    entry->track = block->player;
    entry->hhigh = block->mode;
    /* the fourth argument is the register the original left in a3 (the image handle); memcpy ignores it */
    NAT_CALL(pp_call_i(0x80007C68u, "iiii", "func_80007c68", 4, pp_ai(nat_map_n64(entry->name)), pp_ai(nat_map_n64(block->name)), pp_ai(13), pp_ai(nat_map_n64(entry->image))),
             memcpy(entry->name, block->name, 13));
    entry->ident_a = block->ident_a;
    entry->ident_b = block->ident_b;
    entry->score = block->score;
    *arg1 = (s8)((pp_heap_block_size(nat_map_n64(entry->image)) + 255) >> 8);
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
