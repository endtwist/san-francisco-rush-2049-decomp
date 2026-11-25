/*
 * pp_lookup_with_output -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The chunk table (ResTab: header, count, entries; N64 words of the file format) lives in the caller's frame or in a record, the out value is a word of
 * the caller. The entry reads the table words into a local ResTab, gives the function a local for the out value and writes the value back when the
 * function changed it. The entries themselves are read by the function through the address accessors.
 */
#include "native/types.h"
#include "native/nat_reschunks.h"

s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out);

static PPRet dc_thunk_pp_lookup_with_output(const PPArg *a)
{
    PPRet r;
    ResTab table;
    s32 out = 0, out0 = 0;

    memset(&r, 0, sizeof r);
    if (a[0].v.i != 0) {
        table.header = nb_get_u32(a[0].v.i);
        table.count = (s32)nb_get_u32(a[0].v.i + 4);
        table.entries = nb_get_u32(a[0].v.i + 8);
    }
    if (a[2].v.i != 0)
        out = out0 = (s32)nb_get_u32(a[2].v.i);
    r.i = (u32)pp_lookup_with_output(a[0].v.i != 0 ? &table : NULL, (s32)a[1].v.i, a[2].v.i != 0 ? &out : NULL);
    if (a[2].v.i != 0 && out != out0)
        nb_put_u32(a[2].v.i, (u32)out);
    return r;
}
const PPPortInfo dc_info_pp_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, dc_thunk_pp_lookup_with_output, 'g' };
