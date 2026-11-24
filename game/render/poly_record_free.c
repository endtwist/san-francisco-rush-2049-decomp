/*
 * poly_record_free — releases a polygon record.
 *
 * Clears the record's vertex count (its active field). If it was the last record in use of the polygon pool (prim_pool.count records), shrinks the
 * pool count past it and past any inactive records just before it.
 *
 * ROM: 0x8008D0C0 (96 bytes)
 */
#include "native/types.h"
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
