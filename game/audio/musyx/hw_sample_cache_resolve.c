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
 * hw_sample_cache_take_line(). Every load appends a 12-byte {length, ROM
 * source, RAM destination} request to the PI request list. One piece gives
 * {ram1, len1, 0}; two pieces are ordered by ROM address. A request is
 * assumed to need at most two pieces.
 *
 * ROM: 0x80012730 (1512 bytes)
 */
#include "pp_rt.h"

#define HEAD   0x80038358u
#define TAIL   0x80038354u
#define NREQ   0x80038028u
#define REQS   0x8003802Cu
#define CNT    0x80038038u
#define PTR    0x8003803Cu

/* one PI request: 0x8002C5E0(*PTR, *CNT += 0xC) -> *PTR, then entry [count] = {len, src, dst}
 * (stored in the ROM order src, len, dst; operands loaded after the call), count++ */
static void dma_call(void)
{
    u32 c = pp_ld_u32(CNT) + 0xCu;
    pp_st_u32(CNT, c);
    pp_st_u32(PTR, pp_call_i(0x8002C5E0u, "ii", "dcache_create_dirty_range", 2, pp_ai(pp_ld_u32(PTR)), pp_ai(c)));
}
#define REQ(k) (pp_ld_u32(REQS) + (u32)pp_ld_u16(NREQ) * 12u + (k))
#define DMA_ENTRY(len, src, dst) do { pp_st_u32(REQ(4), (src)); pp_st_u32(REQ(0), (len)); pp_st_u32(REQ(8), (dst)); \
                                      pp_st_u16(NREQ, (u16)(pp_ld_u16(NREQ) + 1)); } while (0)

void pp_hw_sample_cache_resolve(u32 out, u32 a1, u32 a2, u32 tag)
{
    PP_FRAME(fp, 0x80);
    const u32 end0 = a1 + a2, lo0 = a1 - 0x600u;
    u32 s5 = a1, s3 = a2, s0, nx, s1;
    u32 s4 = 0;
#define PIECE(src, len, ram) do { pp_st_u32(fp + 0x6Cu + 4u * s4, (ram)); pp_st_u32(fp + 0x5Cu + 4u * s4, (src)); \
                                  pp_st_u32(fp + 0x64u + 4u * s4, (len)); s4 = (s4 + 1) & 0xFFFF; } while (0)
    for (s0 = pp_ld_u32(HEAD); s0; s0 = nx) {
        u32 base;
        nx = pp_ld_u32(s0 + 4);
        if (tag != pp_ld_u32(s0 + 0xC))
            continue;
        base = pp_ld_u32(s0 + 8);
        if (!(base < end0) || !(lo0 < base))
            continue;
        {
            u32 fill = pp_ld_u32(s0 + 0x10), rend = s5 + s3;
            if (fill != 0x600u && base + fill < rend) {
                if (!(rend < base + 0x600u))
                    s1 = 0x600u - fill;
                else
                    s1 = (rend - base - fill + 0xFFu) & ~0xFFu;
                pp_st_u32(fp + 0x78u, nx);                 /* spilled across the call */
                dma_call();
                DMA_ENTRY(s1, pp_ld_u32(s0 + 8) + pp_ld_u32(s0 + 0x10), pp_ld_u32(s0 + 0x14) + pp_ld_u32(s0 + 0x10));
                nx = pp_ld_u32(fp + 0x78u);
                pp_st_u32(s0 + 0x10, pp_ld_u32(s0 + 0x10) + s1);
            }
        }
        if (s0 != pp_ld_u32(HEAD)) {                       /* move to the front */
            u32 p = pp_ld_u32(s0), n = pp_ld_u32(s0 + 4);
            if (p) {
                pp_st_u32(p + 4, n);
                p = pp_ld_u32(s0); n = pp_ld_u32(s0 + 4);
            }
            if (n)
                pp_st_u32(n, p);
            else
                pp_st_u32(TAIL, p);
            pp_st_u32(pp_ld_u32(HEAD), s0);
            pp_st_u32(s0, 0);
            pp_st_u32(s0 + 4, pp_ld_u32(HEAD));
            pp_st_u32(HEAD, s0);
        }
        base = pp_ld_u32(s0 + 8);
        if (s5 < base) {                                   /* line covers the request's tail */
            u32 len;
            pp_st_u32(fp + 0x6Cu + 4u * s4, pp_ld_u32(s0 + 0x14));
            pp_st_u32(fp + 0x5Cu + 4u * s4, pp_ld_u32(s0 + 8));
            len = s3 - pp_ld_u32(s0 + 8) + s5;
            pp_st_u32(fp + 0x64u + 4u * s4, len);
            s4 = (s4 + 1) & 0xFFFF;
            s3 -= len;
        } else if (base + pp_ld_u32(s0 + 0x10) < s5 + s3) { /* line covers the request's front */
            u32 len;
            pp_st_u32(fp + 0x6Cu + 4u * s4, pp_ld_u32(s0 + 0x14) + s5 - base);
            pp_st_u32(fp + 0x5Cu + 4u * s4, s5);
            len = pp_ld_u32(s0 + 8) + pp_ld_u32(s0 + 0x10) - s5;
            pp_st_u32(fp + 0x64u + 4u * s4, len);
            s4 = (s4 + 1) & 0xFFFF;
            s3 -= len;
            s5 = pp_ld_u32(s0 + 8) + pp_ld_u32(s0 + 0x10);
        } else {                                           /* request inside the line */
            PIECE(s5, s3, pp_ld_u32(s0 + 0x14) + s5 - base);
            s3 = 0;
            break;
        }
    }
    if (s3) {
        s1 = (s5 - tag) % 0x600u;
        do {
            u32 v1, a2n;
            s0 = pp_call_i(0x80012660u, "i", "hw_sample_cache_take_line", 1, pp_ai(tag));
            v1 = s3 + s1;
            a2n = s5 - s1;
            pp_st_u32(s0 + 8, a2n);
            pp_st_u32(s0 + 0xC, tag);
            if (!(v1 < 0x601u)) {
                u32 len;
                pp_st_u32(s0 + 0x10, 0x600u);
                pp_st_u32(fp + 0x48u, a2n);
                dma_call();
                DMA_ENTRY(0x600u, pp_ld_u32(s0 + 8), pp_ld_u32(s0 + 0x14));
                a2n = pp_ld_u32(fp + 0x48u);
                pp_st_u32(fp + 0x6Cu + 4u * s4, pp_ld_u32(s0 + 0x14) + s1);
                pp_st_u32(fp + 0x5Cu + 4u * s4, pp_ld_u32(s0 + 8) + s1);
                len = 0x600u - s1;
                pp_st_u32(fp + 0x64u + 4u * s4, len);
                s4 = (s4 + 1) & 0xFFFF;
                s5 = a2n + 0x600u;
                s3 -= len;
            } else {
                pp_st_u32(s0 + 0x10, (v1 + 0xFFu) & ~0xFFu);
                dma_call();
                DMA_ENTRY(pp_ld_u32(s0 + 0x10), pp_ld_u32(s0 + 8), pp_ld_u32(s0 + 0x14));
                pp_st_u32(fp + 0x6Cu + 4u * s4, pp_ld_u32(s0 + 0x14) + s1);
                pp_st_u32(fp + 0x5Cu + 4u * s4, pp_ld_u32(s0 + 8) + s1);
                pp_st_u32(fp + 0x64u + 4u * s4, s3);
                s4 = (s4 + 1) & 0xFFFF;
                s3 = 0;
            }
            s1 = 0;
        } while (s3);
    }
#undef PIECE
    if (s4 == 1) {
        pp_st_u32(out, pp_ld_u32(fp + 0x6C));
        pp_st_u16(out + 8, (u16)pp_ld_u32(fp + 0x64));
        pp_st_u16(out + 0xA, 0);
    } else if (pp_ld_u32(fp + 0x5C) < pp_ld_u32(fp + 0x60)) {
        pp_st_u32(out, pp_ld_u32(fp + 0x6C));
        pp_st_u32(out + 4, pp_ld_u32(fp + 0x70));
        pp_st_u16(out + 8, (u16)pp_ld_u32(fp + 0x64));
        pp_st_u16(out + 0xA, (u16)pp_ld_u32(fp + 0x68));
    } else {
        pp_st_u32(out, pp_ld_u32(fp + 0x70));
        pp_st_u32(out + 4, pp_ld_u32(fp + 0x6C));
        pp_st_u16(out + 8, (u16)pp_ld_u32(fp + 0x68));
        pp_st_u16(out + 0xA, (u16)pp_ld_u32(fp + 0x64));
    }
}

PPRet pp_thunk_hw_sample_cache_resolve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_hw_sample_cache_resolve(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_resolve = { "hw_sample_cache_resolve", 0x80012730u, "iiii", 'v', 32, pp_thunk_hw_sample_cache_resolve, 'o' };
