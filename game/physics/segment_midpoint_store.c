/*
 * segment_midpoint_store -- stores the midpoint of two points into a destination record.
 *
 * Takes a SkidMark (the mark under one tire: .obj the destination effect object, .start and .pos the two points). Writes their midpoint to the
 * destination's pos (EffectObj .pos / .f20), sets the destination's enabled flag to 1 and clears the mark's destination pointer.
 *
 * ROM: 0x800AF844
 */
#include "native/types.h"

void segment_midpoint_store(SkidMark *p);

void segment_midpoint_store(SkidMark *p)
{
    EffectObj *d = p->obj;
    s32 i;

    for (i = 0; i < 3; i++)
        d->pos[i] = (p->start[i] + p->pos[i]) * 0.5f;
    d->enabled = 1;
    p->obj = NULL;
}
