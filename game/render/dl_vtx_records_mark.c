/*
 * dl_vtx_records_mark — marks the 16-byte vertex records of a vertex block.
 *
 * Starting at the block address (forced into the 0x80000000 range), sets bit
 * 0x4000 in the u16 at record+6 of each record that does not have it yet and,
 * when arg1 is nonzero and the low 9 bits of that field are nonzero, replaces the
 * s16 at +8 with (low 9 bits << 5) minus its old value. Records are visited
 * until one has bit 0x8000 clear in the field at +6.
 *
 * ROM: 0x800966D8 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "dl_bytes.h"
#include "thunk_words.h"

void dl_vtx_records_mark(u8 *vtx, s32 flag);
void dl_vtx_records_mark_at(u32 vtx, s32 flag);

/* Marks the 16-byte vertex records of a display list's vertex block, from the first one to the one whose bit 15 (+6) is clear: sets bit 14
 * (marked) and, when `flag`, replaces the s16 at +8 by (size << 5) - old for records that carry a size (the low 9 bits of +6). */
void dl_vtx_records_mark(u8 *vtx, s32 flag)
{
    for (;;) {
        u32 keep = dl_be16(vtx + 6);

        if (!(keep & 0x4000)) {
            dl_put16(vtx + 6, keep | 0x4000);
            if (flag) {
                u32 size = keep & 511;

                if (size != 0)
                    dl_put16(vtx + 8, ((size << 5) - (u32)(s32)(s16)dl_be16(vtx + 8)) & 0xFFFF);
            }
        }
        if (!(keep & 0x8000))
            return;
        vtx += 16;
    }
}

/* dl_vtx_records_mark on the vertex block at N64 address `vtx` (the segment bit may be missing): the block runs to the first record without bit 15
 * in its flags (the halfword at +6), gathered and written back around the call. */
void dl_vtx_records_mark_at(u32 vtx, s32 flag)
{
    ThunkBytes block;
    u32 n64 = vtx | 0x80000000u;
    u32 records = 0;

    do {
        records++;
    } while (records < 4096 && (nat_peek_u32(n64 + 16 * (records - 1) + 4) & 0x8000));
    dl_vtx_records_mark(thunk_bytes_load(&block, n64, 16 * records), flag);
    thunk_bytes_store(&block);
}

PPRet pp_thunk_dl_vtx_records_mark(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    dl_vtx_records_mark_at(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dl_vtx_records_mark = { "dl_vtx_records_mark", 0x800966D8u, "ii", 'v', 32, pp_thunk_dl_vtx_records_mark, 'g' };
