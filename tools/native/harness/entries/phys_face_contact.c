/*
 * phys_face_contact -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The contact record "hit" is a record of the caller's stack frame (phys_wheel_pre_pass's; the original gets its address): poly (+0), the face basis
 * m[9] (+4), the corner idx (+40), the box edge (+42) and the depth k (+44), as in the entry of phys_contact_apply. The generated entry mapped the address
 * as a struct of no known type, which gives no object when the case holds none of its words (a perturbed variant that reaches the store into an empty
 * record: NULL). The entry builds the native ContactRecord from those words, runs the function and writes the record back to them; the polygon is the
 * record of the road table at its address.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "physics/contact_native.h"

static PPRet dc_thunk_phys_face_contact(const PPArg *a)
{
    PPRet r;
    ContactRecord hit;
    u32 c = a[2].v.i;
    u32 poly = nt_rd32(c + 0);
    u32 j;

    memset(&r, 0, sizeof r);
    memset(&hit, 0, sizeof hit);
    hit.poly = poly != 0 ? (const CollPoly *)nat_obj_at(NAT_SID_CollPoly, poly) : NULL;
    for (j = 0; j < 9; j++)
        hit.m[j] = nt_rdf(c + 4 + 4 * j);
    hit.idx = (s16)nt_rd16(c + 40);
    hit.edge = (s16)nt_rd16(c + 42);
    hit.k = nt_rdf(c + 44);
    dc_begin();
    phys_face_contact((Car *)dc_arg_struct(NAT_SID_Car, a[0].v.i), (const CollPoly *)dc_arg_struct(NAT_SID_CollPoly, a[1].v.i), &hit);
    dc_end();
    nt_wr32(c + 0, hit.poly != NULL ? nat_obj_n64(hit.poly) : 0);
    for (j = 0; j < 9; j++)
        nt_wrf(c + 4 + 4 * j, hit.m[j]);
    nt_wr16(c + 40, (u16)hit.idx);
    nt_wr16(c + 42, (u16)hit.edge);
    nt_wrf(c + 44, hit.k);
    return r;
}
const PPPortInfo dc_info_phys_face_contact = { "phys_face_contact", 0x800C5644u, "iii", 'v', 32, dc_thunk_phys_face_contact, 'g' };
