/*
 * boot_inflate — the ROM's DEFLATE decoder on a native decoder state.
 *
 * Port of the classic gzip 1.2.4 inflate.c (Mark Adler) as built for the N64, with the three changes the ROM made: the bit
 * buffer is filled 16 bits at a time (two input bytes, low byte first), the Huffman tables come from a bump allocator over one
 * block (no free: the pool is reset), and the output is written straight to the destination (no sliding window: back references
 * read the output itself). Native form: the input and the output are byte buffers, the Huffman tables are native HuftEntry
 * arrays in the pool of one Inflater, the DEFLATE tables are const arrays, and every function is a typed C function over the
 * Inflater (the decoder state the ROM kept in globals).
 *
 * ROM: 0x80004D50 (28 bytes)  huft_pool_init          -> inflater_init
 * ROM: 0x80004D6C (44 bytes)  huft_alloc              -> pool_alloc
 * ROM: 0x80004D98 (1740 bytes)  huft_build            -> huft_build
 * ROM: 0x80005464 (1272 bytes)  inflate_codes         -> inflate_codes
 * ROM: 0x8000595C (544 bytes)  inflate_stored         -> inflate_stored
 * ROM: 0x80005B7C (456 bytes)  inflate_fixed          -> inflate_fixed
 * ROM: 0x80005D44 (1936 bytes)  inflate_dynamic       -> inflate_dynamic
 * ROM: 0x800064D4 (420 bytes)  inflate_block          -> inflate_block
 * ROM: 0x80006678 (92 bytes)  inflate_loop            -> inflate_loop
 * ROM: 0x800066D4 (680 bytes)  inflate_refill         -> next_word (see below)
 * ROM: 0x8000697C (128 bytes)  inflate_ram            -> boot_inflate_ram
 *
 * Where the native decoder differs from the ROM, all of it in cases the ROM could not finish or left undefined:
 *   - the ROM's inflate_refill (input window exhausted) waits for a cartridge DMA that a RAM source never started, so a stream
 *     that needs more input than its length waits for ever; here the missing words read as zero, and a stream that needs more
 *     than two such words is a bad stream (the block returns 1, the bytes written so far are the result, as for a bad block);
 *   - the ROM's Huffman table pool was one 0x2EE0-byte heap block that also held the code-length arrays (it overflowed into the
 *     next heap block on a malformed stream); the arrays are locals here and the pool holds the 1500 table entries of that block,
 *     a stream that needs more is a bad stream (huft_build returns 3, as for an allocation that fails);
 *   - the symbol list of huft_build is tested against the original n like the ROM (not gzip's n = x[g]): the slots of an
 *     incomplete code past its last symbol read the pool memory the ROM never initialised, here zero;
 *   - a back reference that reaches before the start of the output, and an output that would pass its capacity, are a bad
 *     stream (the ROM read or wrote the memory around the destination).
 * The heap block of inflate_ram is still taken and released (heap state is game state), and the cartridge entry
 * (inflate_rom) is the host endpoint of boot_spine.c.
 */
#include <stdlib.h>
#include <string.h>
#include "native/types.h"

void *pp_heap_alloc_top(Heap *heap, u32 size);
void pp_heap_free_locked(void *payload);

/* the pool of the ROM was this heap block, in 8-byte table entries */
#define INFLATE_WORK_BYTES    0x2EE0u
#define INFLATE_POOL_ENTRIES  (INFLATE_WORK_BYTES / 8u)
#define INFLATE_MAX_CODES     288u      /* N_MAX of gzip: the longest code-length list */
#define INFLATE_MAX_LENGTHS   316u      /* 286 literal/length + 30 distance lengths */
#define INFLATE_OVERRUN_WORDS 2u        /* zero words a valid stream's last lookahead can take past its end */

/* huft_build return codes (gzip) */
#define HUFT_OK          0
#define HUFT_INCOMPLETE  1
#define HUFT_OVERSUBSCRIBED         2
#define HUFT_NO_MEMORY   3

/* struct huft of gzip: extra bits (16 + n: a link to a sub-table of n bits; 16: a literal byte; 15: end of block; 99: invalid),
 * the bits of the code, and the value (literal / base length or distance) or the sub-table */
typedef struct HuftEntry HuftEntry;
struct HuftEntry {
    u8 extra;
    u8 bits;
    union {
        u16 value;
        HuftEntry *table;
    } v;
};

typedef struct Inflater {
    const u8 *in;               /* next input byte */
    const u8 *in_end;           /* end of the input */
    u32 overrun_words;          /* zero words read past the end of the input */
    u8 *out_start;
    u8 *out;                    /* next output byte */
    u8 *out_end;
    u32 bit_buffer;
    u32 bit_count;
    u32 pool_used;              /* entries of the pool in use */
    HuftEntry pool[INFLATE_POOL_ENTRIES];
} Inflater;

/* the DEFLATE tables (RFC 1951): the code length order of a dynamic block, the base and extra bits of the length and distance
 * codes (the two 99s of the length extras: codes 286 and 287 are invalid), the masks of the low n bits, and the bits the
 * literal/length and distance tables of a dynamic block look up at once */
static const u32 code_length_order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
static const u16 length_base[31] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0};
static const u16 length_extra[31] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 99, 99};
static const u16 distance_base[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const u16 distance_extra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
static const u16 low_bits_mask[17] = {0x0000, 0x0001, 0x0003, 0x0007, 0x000F, 0x001F, 0x003F, 0x007F, 0x00FF, 0x01FF, 0x03FF, 0x07FF, 0x0FFF, 0x1FFF, 0x3FFF, 0x7FFF, 0xFFFF};
#define LITERAL_TABLE_BITS  9
#define DISTANCE_TABLE_BITS 6

/* register shifts of the ROM use the low 5 bits of the count */
#define SH(v, n) ((u32)(v) << ((n) & 31))
#define SR(v, n) ((u32)(v) >> ((n) & 31))

/* ROM: 0x80004D50 huft_pool_init */
static void inflater_init(Inflater *s, const u8 *src, u32 len, u8 *dst, u32 dst_cap)
{
    s->in = src;
    s->in_end = src + len;
    s->overrun_words = 0;
    s->out_start = dst;
    s->out = dst;
    s->out_end = dst + dst_cap;
    s->bit_buffer = 0;
    s->bit_count = 0;
    s->pool_used = 0;
}

/* The entry `index` of a decoding table. An empty code (every length 0) has no table (huft_build gives NULL, as the ROM); a stream that then
 * decodes a symbol with it makes the ROM read the entry through a null pointer: a TLB miss at address index * 8 + 1, and the game thread
 * stops. The same here, as the game's fault, not a host crash. */
static const HuftEntry *table_entry(const HuftEntry *table, u32 index)
{
    if (table == NULL) pp_fault("inflate: a symbol decoded with an empty code (the ROM reads its null table)", index * 8u + 1u);
    return table + index;
}

/* ROM: 0x80004D6C huft_alloc: n entries from the pool (NULL when the pool is exhausted) */
static HuftEntry *pool_alloc(Inflater *s, u32 n)
{
    HuftEntry *entries;

    if (n > INFLATE_POOL_ENTRIES - s->pool_used) {
        return NULL;
    }
    entries = s->pool + s->pool_used;
    s->pool_used += n;
    return entries;
}

/* the 16 input bits of one NEEDBITS step: two input bytes (low byte first) while the input lasts, else the refill of the
 * ROM (the next input window): here zero */
static u32 next_word(Inflater *s)
{
    u32 word;

    if (s->in < s->in_end) {
        word = (u32)s->in[0];
        if (s->in + 1 < s->in_end) {
            word |= (u32)s->in[1] << 8;
        }
        s->in += 2;
        return word;
    }
    s->overrun_words++;
    return 0;
}

/* NEEDBITS(n): the ROM inlines it at every site (k < n: or the 16-bit word shifted by k into the buffer, k += 16).
 * False when the stream is past what a valid stream can read. */
static int need_bits(Inflater *s, u32 *b, u32 *k, u32 n)
{
    while (*k < n) {
        *b |= SH(next_word(s), *k);
        *k += 16;
    }
    return s->overrun_words <= INFLATE_OVERRUN_WORDS;
}
#define NEEDBITS(n) do { if (!need_bits(s, &b, &k, (u32)(n))) return 1; } while (0)

/* ROM: 0x80004D98 huft_build: the decoding table of the n code lengths in lengths[]. Codes with a value below `simple` are
 * literals / end of block (simple is 257 for the length table, 0 for the distance table, 19 for the code-length table), the
 * others index base[] and extra[] (NULL for the code-length table). *table gets the first table (NULL for an empty set),
 * *table_bits the bits it looks up at once (at most the value it came in with). Returns HUFT_OK, HUFT_INCOMPLETE (an
 * incomplete set, usable when it has a single code), HUFT_OVERSUBSCRIBED (over-subscribed) or HUFT_NO_MEMORY. */
static s32 huft_build(Inflater *s, const u32 *lengths, u32 n, u32 simple, const u16 *base, const u16 *extra,
                      HuftEntry **table, s32 *table_bits)
{
    u32 count[17];                  /* c: the number of codes of each length */
    u32 offset[17];                 /* x: the next value slot of each length */
    u32 values[INFLATE_MAX_CODES];  /* v: the symbols in order of code length */
    HuftEntry *level_table[16];     /* u: the table of each level */
    u32 level_code[16];             /* x[0..]: the code prefix of each level */
    HuftEntry entry;                /* r: the entry being filled in */
    HuftEntry **link = table;       /* t: where the next table pointer goes */
    HuftEntry *q;
    const u32 *cp;
    const u32 *vp;
    u32 i, j, f, a, z, mask, xp;
    s32 k, g, h, l, w, y;

    memset(count, 0, sizeof count);
    memset(values, 0, sizeof values);
    cp = lengths;
    i = n;
    do {
        count[*cp]++;
        cp++;
    } while (--i);
    if (count[0] == n) {
        *table = NULL;
        *table_bits = 0;
        return HUFT_OK;
    }
    l = *table_bits;
    for (j = 1; j != 17; j++) {
        if (count[j] != 0) break;
    }
    k = (s32)j;
    if ((u32)l < j) l = (s32)j;
    for (i = 16; i != 0; i--) {
        if (count[i] != 0) break;
    }
    g = (s32)i;
    if (i < (u32)l) l = (s32)i;
    *table_bits = l;
    for (y = (s32)SH(1, j); j < i; j++, y = (s32)((u32)y << 1)) {
        y -= (s32)count[j];
        if (y < 0) return HUFT_OVERSUBSCRIBED;
    }
    y -= (s32)count[i];
    if (y < 0) return HUFT_OVERSUBSCRIBED;
    count[i] += (u32)y;
    offset[1] = 0;
    j = 0;
    cp = count + 1;
    xp = 2;
    while (--i) {
        j += *cp;
        cp++;
        offset[xp] = j;
        xp++;
    }
    cp = lengths;
    i = 0;
    do {
        j = *cp;
        cp++;
        if (j != 0) {
            values[offset[j]] = i;
            offset[j]++;
        }
    } while (++i < n);
    i = 0;
    offset[0] = 0;
    vp = values;
    h = -1;
    w = -l;
    level_table[0] = NULL;
    level_code[0] = 0;
    q = NULL;
    z = 0;
    memset(&entry, 0, sizeof entry);
    for (; k <= g; k++) {
        a = count[k];
        while (a--) {
            while (k > w + l) {
                h++;
                w += l;
                z = (u32)(g - w);
                if ((u32)l < z) z = (u32)l;
                j = (u32)(k - w);
                f = SH(1, j);
                if (a + 1 < f) {
                    f -= a + 1;
                    xp = (u32)k;
                    while (++j < z) {
                        xp++;
                        f <<= 1;
                        if (!(count[xp] < f)) break;
                        f -= count[xp];
                    }
                }
                z = SH(1, j);
                q = pool_alloc(s, z + 1);
                if (q == NULL) return HUFT_NO_MEMORY;
                *link = q + 1;
                link = &q->v.table;
                *link = NULL;
                q++;
                level_table[h] = q;
                if (h != 0) {
                    level_code[h] = i;
                    entry.bits = (u8)l;
                    entry.extra = (u8)(j + 16);
                    entry.v.table = q;
                    level_table[h - 1][SR(i, w - l)] = entry;
                }
            }
            mask = SH(1, w) - 1;
            entry.bits = (u8)(k - w);
            if (!(vp < values + n)) {
                entry.extra = 99;
            } else if (*vp < simple) {
                entry.extra = (u8)(*vp < 256 ? 16 : 15);
                entry.v.value = (u16)*vp;
                vp++;
            } else {
                entry.extra = (u8)extra[*vp - simple];
                entry.v.value = base[*vp - simple];
                vp++;
            }
            f = SH(1, k - w);
            for (j = SR(i, w); j < z; j += f) {
                q[j] = entry;
            }
            for (j = SH(1, k + 31); i & j; j >>= 1) i ^= j;
            i ^= j;
            while ((i & mask) != level_code[h]) {
                w -= l;
                mask = SH(1, w) - 1;
                h--;
            }
        }
    }
    return y != 0 && g != 1;
}

/* ROM: 0x80005464 inflate_codes: the literal / length and distance codes of one block with the tables tl and td (bl and bd bits
 * looked up first). Returns 0 at the end of the block, 1 for a bad code or a stream that cannot go on. */
static s32 inflate_codes(Inflater *s, const HuftEntry *tl, const HuftEntry *td, s32 bl, s32 bd)
{
    u32 b, k, e, n, dist;
    u32 mask_literal = low_bits_mask[bl];
    u32 mask_distance = low_bits_mask[bd];
    const HuftEntry *t;

    b = s->bit_buffer;
    k = s->bit_count;
    for (;;) {
        NEEDBITS(bl);
        t = table_entry(tl, b & mask_literal);
        e = t->extra;
        while (e > 16) {
            if (e == 99) return 1;
            b = SR(b, t->bits);
            k -= t->bits;
            e -= 16;
            NEEDBITS(e);
            t = t->v.table + (low_bits_mask[e] & b);
            e = t->extra;
        }
        b = SR(b, t->bits);
        k -= t->bits;
        if (e == 16) {
            if (s->out >= s->out_end) return 1;
            *s->out++ = (u8)t->v.value;
            continue;
        }
        if (e == 15) {
            s->bit_buffer = b;
            s->bit_count = k;
            return 0;
        }
        NEEDBITS(e);
        n = (low_bits_mask[e] & b) + t->v.value;
        k -= e;
        b = SR(b, e);
        NEEDBITS(bd);
        t = table_entry(td, b & mask_distance);
        e = t->extra;
        while (e > 16) {
            if (e == 99) return 1;
            b = SR(b, t->bits);
            k -= t->bits;
            e -= 16;
            NEEDBITS(e);
            t = t->v.table + (low_bits_mask[e] & b);
            e = t->extra;
        }
        b = SR(b, t->bits);
        k -= t->bits;
        NEEDBITS(e);
        dist = t->v.value + (low_bits_mask[e] & b);
        k -= e;
        b = SR(b, e);
        if (dist > (u32)(s->out - s->out_start) || n > (u32)(s->out_end - s->out)) return 1;
        while (n--) {
            *s->out = s->out[-(s32)dist];
            s->out++;
        }
    }
}

/* ROM: 0x8000595C inflate_stored: a stored block (length, its complement, the bytes) */
static s32 inflate_stored(Inflater *s)
{
    u32 k = s->bit_count, b = s->bit_buffer, n;

    n = k & 7;
    k -= n;
    b = SR(b, n);
    NEEDBITS(16);
    k -= 16;
    n = b & 0xFFFF;
    b >>= 16;
    NEEDBITS(16);
    if (n != (~b & 0xFFFF)) return 1;
    b >>= 16;
    k -= 16;
    while (n--) {
        NEEDBITS(8);
        if (s->out >= s->out_end) return 1;
        *s->out++ = (u8)b;
        b >>= 8;
        k -= 8;
    }
    s->bit_buffer = b;
    s->bit_count = k;
    return 0;
}

/* ROM: 0x80005B7C inflate_fixed: a block with the fixed codes */
static s32 inflate_fixed(Inflater *s)
{
    u32 lengths[INFLATE_MAX_CODES];
    HuftEntry *tl, *td;
    s32 bl, bd, r;
    u32 i;

    for (i = 0; i < 144; i++) lengths[i] = 8;
    for (; i < 256; i++) lengths[i] = 9;
    for (; i < 280; i++) lengths[i] = 7;
    for (; i < 288; i++) lengths[i] = 8;
    bl = 7;
    r = huft_build(s, lengths, 288, 257, length_base, length_extra, &tl, &bl);
    if (r != HUFT_OK) {
        s->pool_used = 0;
        return r;
    }
    for (i = 0; i < 30; i++) lengths[i] = 5;
    bd = 5;
    r = huft_build(s, lengths, 30, 0, distance_base, distance_extra, &td, &bd);
    if (r > HUFT_INCOMPLETE) {
        s->pool_used = 0;
        return r;
    }
    r = inflate_codes(s, tl, td, bl, bd);
    if (r != 0) return r < 0 ? r : 1;
    s->pool_used = 0;
    return 0;
}

/* ROM: 0x80005D44 inflate_dynamic: a block with its own codes (the code lengths come first, coded with a 19-symbol code) */
static s32 inflate_dynamic(Inflater *s)
{
    u32 lengths[INFLATE_MAX_LENGTHS];
    u32 b, k, num_code_lengths, j, i, last_length, total, nl, nd, mask;
    const HuftEntry *t;
    HuftEntry *tl, *td;
    s32 bl, bd, r;

    k = s->bit_count;
    b = s->bit_buffer;
    NEEDBITS(5);
    k -= 5;
    nl = (b & 0x1F) + 257;
    b >>= 5;
    NEEDBITS(5);
    k -= 5;
    nd = (b & 0x1F) + 1;
    b >>= 5;
    NEEDBITS(4);
    num_code_lengths = (b & 0xF) + 4;
    b >>= 4;
    k -= 4;
    if (!(nl < 287) || !(nd < 31)) return 1;
    j = 0;
    if (num_code_lengths != 0) {
        do {
            NEEDBITS(3);
            lengths[code_length_order[j]] = b & 7;
            j++;
            b >>= 3;
            k -= 3;
        } while (j != num_code_lengths);
    }
    for (; j < 19; j++) {
        lengths[code_length_order[j]] = 0;
    }
    bl = 7;
    r = huft_build(s, lengths, 19, 19, NULL, NULL, &tl, &bl);
    if (r != HUFT_OK) {
        s->pool_used = 0;
        return r;
    }
    total = nl + nd;
    mask = low_bits_mask[bl];
    last_length = 0;
    i = 0;
    if (total != 0) {
        do {
            NEEDBITS(bl);
            t = table_entry(tl, b & mask);
            j = t->bits;
            b = SR(b, j);
            k -= j;
            j = t->v.value;
            if (j < 16) {
                lengths[i] = j;
                i++;
                last_length = j;
            } else if (j == 16) {
                NEEDBITS(2);
                j = (b & 3) + 3;
                b >>= 2;
                k -= 2;
                if (total < i + j) return 1;
                while (j--) {
                    lengths[i] = last_length;
                    i++;
                }
            } else if (j == 17) {
                NEEDBITS(3);
                j = (b & 7) + 3;
                b >>= 3;
                k -= 3;
                if (total < i + j) return 1;
                last_length = 0;
                while (j--) {
                    lengths[i] = 0;
                    i++;
                }
            } else {
                NEEDBITS(7);
                j = (b & 0x7F) + 11;
                b >>= 7;
                k -= 7;
                if (total < i + j) return 1;
                last_length = 0;
                while (j--) {
                    lengths[i] = 0;
                    i++;
                }
            }
        } while (i < total);
    }
    s->pool_used = 0;       /* the code-length table is dropped, the lengths stay */
    s->bit_buffer = b;
    s->bit_count = k;
    bl = LITERAL_TABLE_BITS;
    r = huft_build(s, lengths, nl, 257, length_base, length_extra, &tl, &bl);
    if (r != HUFT_OK) {
        s->pool_used = 0;
        return r;
    }
    bd = DISTANCE_TABLE_BITS;
    r = huft_build(s, lengths + nl, nd, 0, distance_base, distance_extra, &td, &bd);
    if (r != HUFT_OK) {
        s->pool_used = 0;
        return r;
    }
    r = inflate_codes(s, tl, td, bl, bd);
    if (r != 0) return r < 0 ? r : 1;
    s->pool_used = 0;
    return 0;
}

/* ROM: 0x800064D4 inflate_block: one block; *last is set to its last-block flag */
static s32 inflate_block(Inflater *s, u32 *last)
{
    u32 k = s->bit_count, b = s->bit_buffer, type;

    NEEDBITS(1);
    k -= 1;
    *last = b & 1;
    b >>= 1;
    NEEDBITS(2);
    type = b & 3;
    b >>= 2;
    s->bit_buffer = b;
    s->bit_count = k - 2;
    if (type == 2) return inflate_dynamic(s);
    if (type == 0) return inflate_stored(s);
    if (type == 1) return inflate_fixed(s);
    return 1;
}

/* ROM: 0x80006678 inflate_loop: every block of the stream; 1 on a bad block */
static s32 inflate_loop(Inflater *s)
{
    u32 last;

    s->bit_count = 0;
    s->bit_buffer = 0;
    do {
        if (inflate_block(s, &last) != 0) return 1;
    } while (last == 0);
    return 0;
}

/* ROM: 0x8000697C inflate_ram (src, len, dst): the DEFLATE stream of len bytes at src into dst (capacity dst_cap); returns the
 * number of bytes written. The ROM's Huffman pool was a 0x2EE0-byte block from the top of the default heap; the block is
 * still taken and returned, so the heap is left as the ROM left it. The decoder globals are left as the ROM leaves them (as
 * boot_spine.c inflate_rom_to does for the cartridge entry): the input pointer at the next unread byte, the input end, the output
 * pointer past the last byte written, the bit buffer and count of the last block, the pool base (the work block's address), size
 * and the bytes of it the tables took (8 per entry). Not reproduced: the code-length arrays the ROM also took from the pool (locals
 * here) and the tables' bytes in the work block (scratch the game never reads back). */
u32 heap_payload_origin(const void *p);   /* native/nat_heap.h */
u32 boot_inflate_ram(const u8 *src, u32 len, u8 *dst, u32 dst_cap)
{
    Inflater state;
    void *work;

    inflater_init(&state, src, len, dst, dst_cap);
    outptr = dst;
    inptr = (void *)src;
    inend = (u8 *)src + len;
    work = pp_heap_alloc_top(NULL, INFLATE_WORK_BYTES);
    inflate_pool_base = heap_payload_origin(work);
    psize = INFLATE_WORK_BYTES;
    used = 0;
    inflate_loop(&state);
    pp_heap_free_locked(work);
    inptr = (void *)state.in;
    outptr = state.out;
    bitbuf = state.bit_buffer;
    bitcnt = state.bit_count;
    used = state.pool_used * 8u;
    return (u32)(state.out - state.out_start);
}
