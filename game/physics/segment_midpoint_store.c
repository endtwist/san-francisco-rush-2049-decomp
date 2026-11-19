/*
 * segment_midpoint_store — stores the midpoint of two points into a destination record.
 *
 * Takes a record whose word +0 points at the destination, with a point at +4
 * and another at +16. Writes their midpoint to destination+16..24, sets
 * destination+32 to 1 and clears the record's destination pointer.
 *
 * Native: the record is a SkidMark (the mark under one tire: .obj, .start, .pos), its destination the EffectObj it points at (.pos,
 * .f20); the record's destination pointer is cleared to NULL.
 *
 * ROM: 0x800AF844 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void segment_midpoint_store(SkidMark *p);

/* segment_midpoint_store @ 0x800AF844 */
void segment_midpoint_store(SkidMark *p)
{
    EffectObj *d = p->obj;
    s32 i;

    for (i = 0; i < 3; i++)
        d->pos[i] = (p->start[i] + p->pos[i]) * 0.5f;
    d->enabled = 1;
    p->obj = NULL;
}

PPRet pp_thunk_segment_midpoint_store(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    segment_midpoint_store((SkidMark *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_segment_midpoint_store = { "segment_midpoint_store", 0x800AF844u, "i", 'v', 32, pp_thunk_segment_midpoint_store, 'g' };
