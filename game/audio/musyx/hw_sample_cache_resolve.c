/*
 * hw_sample_cache_resolve — MusyX hardware layer: maps a byte range of a
 * streamed sample to cached RAM.
 *
 * `out` receives {ram1, ram2, len1, len2} (two u32 addresses and two u16
 * lengths) describing where the range [offset, offset + length) of the
 * sample whose ROM address is `tag` can be read. The cache is a list of
 * 0x600-byte lines (most recently used at sample_cache_newest); each node holds the
 * ROM base, the sample tag, the bytes filled and the RAM buffer. Lines of
 * this sample that overlap the range are topped up (to 0x600, or to the end
 * of the request rounded up to 0x100), moved to the front, and the part they
 * cover is cut off the request. What is left is loaded into lines taken with
 * pp_hw_sample_cache_take_line(). Every load appends a 12-byte {length, ROM
 * source, RAM destination} request to the PI request list. One piece gives
 * {ram1, len1, 0}; two pieces are ordered by ROM address. A request is
 * assumed to need at most two pieces; longer ones keep their pieces in the ROM frame's overlapping tables (see PIECE_SRC below).
 *
 * Native: the cache lines are CacheLine (heap_8010FC80_6144) records linked by real pointers (sample_cache_newest, sample_cache_oldest, sample_cache_free), the request list the PiRequest
 * array pi_requests, `out` an AudioPieces, the pieces of the call three local arrays. The tag, the ROM base of a line and the request offset are
 * SampleSource words (nl_samplebank.h), compared and added to, never read as addresses; the buffer of a line (buffer) is the RAM address the
 * piece reports, which the sound frame command still carries as a word. Each load is one dma_call: the data-cache hint of the original (the
 * recorded dcache_create_dirty_range call under the harness, no call in the end state) and the request entry.
 *
 * ROM: 0x80012730 (1512 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_audio_types.h"

typedef heap_8010FC80_6144 CacheLine;   /* a 0x600-byte line of the sample cache: ROM base, tag, bytes filled, RAM buffer, links */

void pp_hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag);
CacheLine *pp_hw_sample_cache_take_line(u32 tag);

/* One PI request: the data-cache hint with the running counter (+0xC), then the request {length, source, destination} at pi_requests[pi_request_count], count++. */
static void dma_request(u32 length, u32 source, u32 destination)
{
    PiRequest *request;
    dcache_hint_counter = dcache_hint_counter + 0xC;
    request = &pi_requests[pi_request_count];
    request->src = source;
    request->length = length;
    request->dst = destination;
    pi_request_count = (u16)(pi_request_count + 1);
}

/* The pieces found so far. The ROM function keeps them in one stack area of 4-byte entries starting at +0x5C of its frame: the source of piece n at
 * +0x5C + 4n, its length at +0x64 + 4n, its RAM address at +0x6C + 4n. The three tables therefore overlap from the third piece on (source 2 is
 * length 0, source 3 is length 1, length 2 and source 4 are RAM 0, ...); a request of at most two pieces never sees it, a longer one reads and writes
 * the shared words exactly as the ROM does. Entry n of the frame words is addressed through these macros; the area ends where the ROM keeps its
 * saved result pointer (+0x80), so a sixth piece (RAM 5) would overwrite that pointer in the ROM and is a fault here. */
#define PIECE_FRAME_WORDS 9
#define PIECE_SRC(n) NAT_AT(frame, (n))
#define PIECE_LEN(n) NAT_AT(frame, 2 + (n))
#define PIECE_RAM(n) NAT_AT(frame, 4 + (n))

static CacheLine *take_line(u32 tag)
{
    CacheLine *line;
    line = pp_hw_sample_cache_take_line(tag);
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
    u32 frame[PIECE_FRAME_WORDS] = { 0 };   /* the three piece tables share one stack area, as in the ROM function */
    CacheLine *line;
    CacheLine *older;
    for (line = sample_cache_newest; line != NULL; line = older) {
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
                dma_request(skip, line->sample_start + line->sample_end, line->buffer + line->sample_end);
                line->sample_end = line->sample_end + skip;
            }
        }
        if (line != sample_cache_newest) {                          /* move to the front */
            CacheLine *newer = line->next_node;
            CacheLine *prev = line->prev_node;
            if (newer != NULL)
                newer->prev_node = prev;
            if (prev != NULL)
                prev->next_node = newer;
            else
                sample_cache_oldest = newer;
            sample_cache_newest->next_node = line;
            line->next_node = NULL;
            line->prev_node = sample_cache_newest;
            sample_cache_newest = line;
        }
        base = line->sample_start;
        if (start < base) {                                 /* line covers the request's sample_cache_oldest */
            u32 len;
            PIECE_RAM(count) = line->buffer;
            PIECE_SRC(count) = line->sample_start;
            len = left - line->sample_start + start;
            PIECE_LEN(count) = len;
            count++;
            left -= len;
        } else if (base + line->sample_end < start + left) { /* line covers the request's front */
            u32 len;
            PIECE_RAM(count) = line->buffer + start - base;
            PIECE_SRC(count) = start;
            len = line->sample_start + line->sample_end - start;
            PIECE_LEN(count) = len;
            count++;
            left -= len;
            start = line->sample_start + line->sample_end;
        } else {                                            /* request inside the line */
            PIECE_RAM(count) = line->buffer + start - base;
            PIECE_SRC(count) = start;
            PIECE_LEN(count) = left;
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
                dma_request(0x600u, line->sample_start, line->buffer);
                PIECE_RAM(count) = line->buffer + skip;
                PIECE_SRC(count) = line->sample_start + skip;
                len = 0x600u - skip;
                PIECE_LEN(count) = len;
                count++;
                start = line_start + 0x600u;
                left -= len;
            } else {
                line->sample_end = (end_in_line + 0xFFu) & ~0xFFu;
                dma_request(line->sample_end, line->sample_start, line->buffer);
                PIECE_RAM(count) = line->buffer + skip;
                PIECE_SRC(count) = line->sample_start + skip;
                PIECE_LEN(count) = left;
                count++;
                left = 0;
            }
            skip = 0;
        } while (left != 0);
    }
    if (count == 1) {
        out->ram[0] = PIECE_RAM(0);
        out->len[0] = (u16)PIECE_LEN(0);
        out->len[1] = 0;
    } else if (PIECE_SRC(0) < PIECE_SRC(1)) {
        out->ram[0] = PIECE_RAM(0);
        out->ram[1] = PIECE_RAM(1);
        out->len[0] = (u16)PIECE_LEN(0);
        out->len[1] = (u16)PIECE_LEN(1);
    } else {
        out->ram[0] = PIECE_RAM(1);
        out->ram[1] = PIECE_RAM(0);
        out->len[0] = (u16)PIECE_LEN(1);
        out->len[1] = (u16)PIECE_LEN(0);
    }
}
