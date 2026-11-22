/*
 * hw_sample_cache_resolve — MusyX hardware layer: maps a byte range of a
 * streamed sample to cached RAM.
 *
 * `out` receives {ram1, ram2, len1, len2} (two u32 addresses and two u16
 * lengths) describing where the range [offset, offset + length) of the
 * sample whose ROM address is `tag` can be read. The cache is a list of
 * 0x600-byte lines (most recently used at 0x80038358); each node holds the
 * ROM base, the sample tag, the bytes filled and the RAM buffer. Lines of
 * this sample that overlap the range are topped up (to 0x600, or to the end
 * of the request rounded up to 0x100), moved to the front, and the part they
 * cover is cut off the request. What is left is loaded into lines taken with
 * pp_hw_sample_cache_take_line(). Every load appends a 12-byte {length, ROM
 * source, RAM destination} request to the PI request list. One piece gives
 * {ram1, len1, 0}; two pieces are ordered by ROM address. A request is
 * assumed to need at most two pieces.
 *
 * Native: the cache lines are heap_8010FC80_6144 records linked by real pointers (head_038358, tail, unk_8003835C), the request list the PiRequest
 * array recs, `out` an AudioPieces, the pieces of the call three local arrays. The tag, the ROM base of a line and the request offset are
 * SampleSource words (nl_samplebank.h), compared and added to, never read as addresses; the buffer of a line (unk_14) is the RAM address the
 * piece reports, which the sound frame command still carries as a word. Each load is one dma_call: the data-cache hint of the original (the
 * recorded dcache_create_dirty_range call under the harness, no call in the end state) and the request entry.
 *
 * ROM: 0x80012730 (1512 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "native/nat_pireq.h"
#include "native/nat_audio_types.h"
#include "rom_calls.h"

void pp_hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag);
heap_8010FC80_6144 *pp_hw_sample_cache_take_line(u32 tag);

/* One PI request: the data-cache hint with the running counter (+0xC), then the request {length, source, destination} at recs[nrec], nrec++. */
static void dma_request(u32 length, u32 source, u32 destination)
{
    PiRequest *request;
    counter = counter + 0xC;
    NAT_CALL(handle = dcache_create_dirty_range(handle, counter), (void)0);
    request = &recs[nrec];
    request->src = source;
    request->length = length;
    request->dst = destination;
    nrec = (u16)(nrec + 1);
}

static heap_8010FC80_6144 *take_line(u32 tag)
{
    heap_8010FC80_6144 *line;
    NAT_CALL(line = (heap_8010FC80_6144 *)nat_map_host(hw_sample_cache_take_line(tag)), line = pp_hw_sample_cache_take_line(tag));
    return line;
}

void pp_hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag)
{
    const u32 end0 = a1 + a2;
    const u32 lo0 = a1 - 0x600u;
    u32 start = a1;          /* the part of the request still to find */
    u32 left = a2;
    u32 skip;
    u32 count = 0;           /* pieces found */
    u32 piece_ram[4] = { 0 };
    u32 piece_src[4] = { 0 };
    u32 piece_len[4] = { 0 };
    heap_8010FC80_6144 *line;
    heap_8010FC80_6144 *older;
    for (line = head_038358; line != NULL; line = older) {
        u32 base;
        older = line->prev_node;
        if (tag != line->tag)
            continue;
        base = line->sample_start;
        if (!(base < end0) || !(lo0 < base))
            continue;
        {
            u32 fill = line->sample_end;
            u32 rend = start + left;
            if (fill != 0x600u && base + fill < rend) {
                if (!(rend < base + 0x600u))
                    skip = 0x600u - fill;
                else
                    skip = (rend - base - fill + 0xFFu) & ~0xFFu;
                dma_request(skip, line->sample_start + line->sample_end, line->unk_14 + line->sample_end);
                line->sample_end = line->sample_end + skip;
            }
        }
        if (line != head_038358) {                          /* move to the front */
            heap_8010FC80_6144 *newer = line->next_node;
            heap_8010FC80_6144 *prev = line->prev_node;
            if (newer != NULL)
                newer->prev_node = prev;
            if (prev != NULL)
                prev->next_node = newer;
            else
                tail = newer;
            head_038358->next_node = line;
            line->next_node = NULL;
            line->prev_node = head_038358;
            head_038358 = line;
        }
        base = line->sample_start;
        if (start < base) {                                 /* line covers the request's tail */
            u32 len;
            piece_ram[count] = line->unk_14;
            piece_src[count] = line->sample_start;
            len = left - line->sample_start + start;
            piece_len[count] = len;
            count++;
            left -= len;
        } else if (base + line->sample_end < start + left) { /* line covers the request's front */
            u32 len;
            piece_ram[count] = line->unk_14 + start - base;
            piece_src[count] = start;
            len = line->sample_start + line->sample_end - start;
            piece_len[count] = len;
            count++;
            left -= len;
            start = line->sample_start + line->sample_end;
        } else {                                            /* request inside the line */
            piece_ram[count] = line->unk_14 + start - base;
            piece_src[count] = start;
            piece_len[count] = left;
            count++;
            left = 0;
            break;
        }
    }
    if (left != 0) {
        skip = (start - tag) % 0x600u;
        do {
            u32 end_in_line;
            u32 line_start;
            line = take_line(tag);
            end_in_line = left + skip;
            line_start = start - skip;
            line->sample_start = line_start;
            line->tag = tag;
            if (!(end_in_line < 0x601u)) {
                u32 len;
                line->sample_end = 0x600u;
                dma_request(0x600u, line->sample_start, line->unk_14);
                piece_ram[count] = line->unk_14 + skip;
                piece_src[count] = line->sample_start + skip;
                len = 0x600u - skip;
                piece_len[count] = len;
                count++;
                start = line_start + 0x600u;
                left -= len;
            } else {
                line->sample_end = (end_in_line + 0xFFu) & ~0xFFu;
                dma_request(line->sample_end, line->sample_start, line->unk_14);
                piece_ram[count] = line->unk_14 + skip;
                piece_src[count] = line->sample_start + skip;
                piece_len[count] = left;
                count++;
                left = 0;
            }
            skip = 0;
        } while (left != 0);
    }
    if (count == 1) {
        out->ram[0] = piece_ram[0];
        out->len[0] = (u16)piece_len[0];
        out->len[1] = 0;
    } else if (piece_src[0] < piece_src[1]) {
        out->ram[0] = piece_ram[0];
        out->ram[1] = piece_ram[1];
        out->len[0] = (u16)piece_len[0];
        out->len[1] = (u16)piece_len[1];
    } else {
        out->ram[0] = piece_ram[1];
        out->ram[1] = piece_ram[0];
        out->len[0] = (u16)piece_len[1];
        out->len[1] = (u16)piece_len[0];
    }
}

/* The harness thunk: the output record is three state words, the request list a window (nat_pireq.h). */
PPRet pp_thunk_hw_sample_cache_resolve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    AudioPieces pieces;
    u32 w2 = nat_word_get(a[0].v.i + 8);
    NatPiWindow window;
    u32 before[3];
    pieces.ram[0] = nat_word_get(a[0].v.i);
    pieces.ram[1] = nat_word_get(a[0].v.i + 4);
    pieces.len[0] = (u16)(w2 >> 16);
    pieces.len[1] = (u16)w2;
    before[0] = pieces.ram[0]; before[1] = pieces.ram[1]; before[2] = w2;
    nat_pireq_open(&window, 3);
    pp_hw_sample_cache_resolve(&pieces, a[1].v.i, a[2].v.i, a[3].v.i);
    nat_pireq_close(&window);
    w2 = (u32)pieces.len[0] << 16 | pieces.len[1];
    if (pieces.ram[0] != before[0])
        nat_word_put(a[0].v.i, pieces.ram[0]);
    if (pieces.ram[1] != before[1])
        nat_word_put(a[0].v.i + 4, pieces.ram[1]);
    if (w2 != before[2])
        nat_word_put(a[0].v.i + 8, w2);
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_resolve = { "hw_sample_cache_resolve", 0x80012730u, "iiii", 'v', 32, pp_thunk_hw_sample_cache_resolve, 'o' };
