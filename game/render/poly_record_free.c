/*
 * poly_record_free — releases a polygon record.
 *
 * Clears the record's active field (s16 at +0). If it was the last record in
 * use of the polygon pool (88 bytes each), shrinks the pool count
 * past it and past any inactive records just before it.
 *
 * ROM: 0x8008D0C0 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "poly_native.h"

void poly_record_free(s32 record);

/* Frees polygon record `record` (vertex count 0). When it was the last record in use, the pool's count drops past it and past the free records
 * below it. (The ROM reads the record below record 0 when the count reaches 0; the count ends the walk there, so that read decides nothing.)
 * The ROM compares the record's end with the pool's end as 32-bit addresses (base + n * 88), so a count that differs from record + 1 only in the
 * bits above 2^29 still matches. */
void poly_record_free(s32 record)
{
    POLY_RECORD(record).count = 0;
    if ((u32)(record + 1) * 88u == (u32)prim_pool.count * 88u) {
        do {
            prim_pool.count -= 1;
            record -= 1;
            if (record >= 0 && POLY_RECORD(record).count != 0)
                break;
        } while (prim_pool.count > 0);
    }
}

PPRet pp_thunk_poly_record_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    poly_record_free(poly_record_of(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_poly_record_free = { "poly_record_free", 0x8008D0C0u, "i", 'v', 32, pp_thunk_poly_record_free, 'g' };
