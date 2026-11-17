/*
 * hw_codebook_fetch — MusyX hardware layer: returns the RDRAM copy of a
 * sample's ADPCM codebook.
 *
 * `id` is the codebook's ROM address. A cached node for it gets its
 * countdown reset to 2 and its buffer is returned. On a miss a node is taken
 * from the free list (or, if that is empty, the first active node whose
 * countdown is 0), moved to the head of the active list, and a 12-byte
 * request {0x100 bytes, ROM address, buffer} is appended to the PI DMA
 * request list; the buffer is returned straight away and is filled when the
 * list runs.
 *
 * ROM: 0x80012234 (372 bytes)
 */
#include "pp_rt.h"

#define ACTIVE   0x80038344u
#define FREEL    0x80038348u
#define COUNTER  0x80038038u
#define HANDLE   0x8003803Cu
#define NREC     0x80038028u
#define RECS     0x8003802Cu

u32 pp_hw_codebook_fetch(u32 id)
{
    u32 head = pp_ld_u32(ACTIVE), n, fr, c, r;
    for (n = head; n != 0; n = pp_ld_u32(n)) {
        if (pp_ld_u32(n + 0xC) == id) {
            pp_st_u16(n + 0x10, 2);
            return pp_ld_u32(n + 8);
        }
    }
    fr = pp_ld_u32(FREEL);
    if (fr != 0) {
        u32 nx = pp_ld_u32(fr);
        pp_st_u32(FREEL, nx);
        if (nx != 0) {
            pp_st_u32(nx + 4, 0);
            head = pp_ld_u32(ACTIVE);
        }
        if (head != 0) {
            pp_st_u32(head + 4, fr);
            head = pp_ld_u32(ACTIVE);
        }
        pp_st_u32(fr, head);
        pp_st_u32(ACTIVE, fr);
        n = fr;
    } else {
        n = head;
        while (n != 0 && pp_ld_u16(n + 0x10) != 0)
            n = pp_ld_u32(n);
    }
    pp_st_u16(n + 0x10, 2);
    pp_st_u32(n + 0xC, id);
    c = pp_ld_u32(COUNTER) + 0xC;
    pp_st_u32(pp_sp + 0, id);                         /* sw a2, 0x20(sp): caller home slot */
    pp_st_u32(COUNTER, c);
    r = pp_call_i(0x8002C5E0u, "ii", "dcache_create_dirty_range", 2, pp_ai(pp_ld_u32(HANDLE)), pp_ai(c));
    pp_st_u32(HANDLE, r);
    pp_st_u32(pp_ld_u32(RECS) + pp_ld_u16(NREC) * 12u + 4, id);
    pp_st_u32(pp_ld_u32(RECS) + pp_ld_u16(NREC) * 12u + 0, 0x100);
    pp_st_u32(pp_ld_u32(RECS) + pp_ld_u16(NREC) * 12u + 8, pp_ld_u32(n + 8));
    pp_st_u16(NREC, (u16)(pp_ld_u16(NREC) + 1));
    return pp_ld_u32(n + 8);
}

PPRet pp_thunk_hw_codebook_fetch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_hw_codebook_fetch(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_codebook_fetch = { "hw_codebook_fetch", 0x80012234u, "i", 'i', 32, pp_thunk_hw_codebook_fetch, 'o' };
