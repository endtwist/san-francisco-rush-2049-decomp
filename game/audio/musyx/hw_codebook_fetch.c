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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

#define ACTIVE   0x80038344u
#define FREEL    0x80038348u
#define COUNTER  0x80038038u
#define HANDLE   0x8003803Cu
#define NREC     0x80038028u
#define RECS     0x8003802Cu

u32 pp_hw_codebook_fetch(u32 id)
{
    u32 head = LD(g_active), n, fr, c, r;
    for (n = head; n != 0; n = LDR(heap_8010FC80_1920, n, next)) {
        if (LDR(heap_8010FC80_1920, n, id) == id) {
            STR(heap_8010FC80_1920, n, countdown, 2);
            return pp_ld_u32(n + 8);
        }
    }
    fr = LD(g_freel);
    if (fr != 0) {
        u32 nx = LDR(heap_8010FC80_1920, fr, next);
        ST(g_freel, nx);
        if (nx != 0) {
            pp_st_u32(nx + 4, 0);
            head = LD(g_active);
        }
        if (head != 0) {
            pp_st_u32(head + 4, fr);
            head = LD(g_active);
        }
        STR(heap_8010FC80_1920, fr, next, head);
        ST(g_active, fr);
        n = fr;
    } else {
        n = head;
        while (n != 0 && LDR(heap_8010FC80_1920, n, countdown) != 0)
            n = LDR(heap_8010FC80_1920, n, next);
    }
    STR(heap_8010FC80_1920, n, countdown, 2);
    STR(heap_8010FC80_1920, n, id, id);
    c = LD(g_counter) + 0xC;
    pp_st_u32(pp_sp + 0, id);                         /* sw a2, 0x20(sp): caller home slot */
    ST(g_counter, c);
    r = dcache_create_dirty_range(LD(g_handle), c);
    ST(g_handle, r);
    pp_st_u32(LD(g_recs) + LD(nrec) * 12u + 4, id);
    pp_st_u32(LD(g_recs) + LD(nrec) * 12u + 0, 0x100);
    pp_st_u32(LD(g_recs) + LD(nrec) * 12u + 8, pp_ld_u32(n + 8));
    ST(nrec, (u16)(LD(nrec) + 1));
    return pp_ld_u32(n + 8);
}

PPRet pp_thunk_hw_codebook_fetch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_hw_codebook_fetch(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_codebook_fetch = { "hw_codebook_fetch", 0x80012234u, "i", 'i', 32, pp_thunk_hw_codebook_fetch, 'o' };
