/*
 * prim_alloc -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function returns the index of the polygon record (-1: all in use); the original returned the record's address (0: none), so the entry
 * maps the index back to the address. The positions (at most four vertices of three floats) and the colour word are read through the address
 * accessors into locals.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "poly_native.h"

s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);

static PPRet dc_thunk_prim_alloc(const PPArg *a)
{
    PPRet r;
    f32 positions[12];
    u32 color;
    s32 record;
    u32 i;

    memset(&r, 0, sizeof r);
    if (a[1].v.i != 0)
        for (i = 0; i < 12; i++)
            positions[i] = nt_rdf(a[1].v.i + 4 * i);
    if (a[3].v.i != 0)
        color = nt_rd32(a[3].v.i);
    record = prim_alloc((s32)a[0].v.i, a[1].v.i != 0 ? (const Vec3 *)positions : NULL, (u16)a[2].v.i, a[3].v.i != 0 ? &color : NULL, (u16)a[4].v.i,
                        (s32)a[5].v.i);
    r.i = record < 0 ? 0 : nat_map_n64(&POLY_RECORD(record));
    return r;
}
const PPPortInfo dc_info_prim_alloc = { "prim_alloc", 0x800A78BCu, "iiiiii", 'i', 32, dc_thunk_prim_alloc, 'g' };
