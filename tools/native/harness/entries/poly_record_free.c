/*
 * poly_record_free -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The argument is the address of a polygon record of the pool; the native function takes its index.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"

void poly_record_free(s32 record);

static PPRet dc_thunk_poly_record_free(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    poly_record_free(poly_record_index((const PolyRecord *)nat_map_host(a[0].v.i)));   /* the record at the recorded address */
    return r;
}
const PPPortInfo dc_info_poly_record_free = { "poly_record_free", 0x8008D0C0u, "i", 'v', 32, dc_thunk_poly_record_free, 'g' };
