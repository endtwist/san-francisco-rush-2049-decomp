/*
 * phys_contact_apply -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The contact record is a record of the caller's stack frame (the original gets its address): poly (+0), the face basis m[9] (+4), the corner idx (+40), the
 * box edge (+42) and the depth k (+44). The entry builds the native ContactRecord from those words; the polygon is the record of the road table at its address.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "physics/contact_native.h"

void phys_contact_apply(Car *car, const ContactRecord *col);

static PPRet dc_thunk_phys_contact_apply(const PPArg *a)
{
    PPRet r;
    ContactRecord col;
    u32 c = a[1].v.i;
    u32 poly = nt_rd32(c + 0);
    u32 j;

    memset(&r, 0, sizeof r);
    memset(&col, 0, sizeof col);
    col.poly = poly != 0 ? (const CollPoly *)nat_obj_at(NAT_SID_CollPoly, poly) : NULL;
    for (j = 0; j < 9; j++)
        col.m[j] = nt_rdf(c + 4 + 4 * j);
    col.idx = (s16)nt_rd16(c + 40);
    col.edge = (s16)nt_rd16(c + 42);
    col.k = nt_rdf(c + 44);
    phys_contact_apply((Car *)dc_arg_struct(NAT_SID_Car, a[0].v.i), &col);
    return r;
}
const PPPortInfo dc_info_phys_contact_apply = { "phys_contact_apply", 0x800C36A0u, "ii", 'v', 32, dc_thunk_phys_contact_apply, 'g' };
