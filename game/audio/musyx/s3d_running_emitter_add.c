/*
 * s3d_running_emitter_add — MusyX 3D sound: records a playing emitter in its
 * group.
 *
 * Finds or creates the group for the emitter's group id (up to 32 groups,
 * records from 0x8004FDA0) and inserts a 12-byte node {next, value, emitter}
 * into the group's running list, which is kept in ascending order of the
 * value passed (the emitter's volume). Nodes come from the array at
 * 0x800502B0, counted at 0x80050430.
 *
 * ROM: 0x8001D944 (304 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_s3d_running_emitter_add(Emitter *object, f32 distance);

/* s3d_running_emitter_add @ 0x8001D944: puts a node for `object` into its group's running list, ascending by distance. A full group
 * table (32) with no group for the object overran into the counters after it in the original: here that is a fault. */
void pp_s3d_running_emitter_add(Emitter *object, f32 distance)
{
    s32 i;
    arr_8004FDA0_t *group;
    arr_800502B0_t *current;
    arr_800502B0_t *previous;
    arr_800502B0_t *node;
    for (i = 0; i < s3d.group_count; i++) {
        if (NAT_AT(arr_8004FDA0, i).identifier == object->group)
            break;
    }
    group = &NAT_AT(arr_8004FDA0, i);
    if (i == s3d.group_count) {
        group->large = NULL;
        group->active = NULL;
        group->identifier = object->group;
        s3d.group_count++;
    }
    previous = NULL;
    current = group->active;
    while (current != NULL) {
        if (distance < current->distance)
            break;
        previous = current;
        current = current->next;
    }
    node = &NAT_AT(arr_800502B0, s3d.running_entry_count);
    if (previous == NULL)
        group->active = node;
    else
        previous->next = node;
    node->next = current;
    node->distance = distance;
    node->object = object;
    s3d.running_entry_count++;
}

PPRet pp_thunk_s3d_running_emitter_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_running_emitter_add((Emitter *)nat_obj_at(NAT_SID_Emitter, a[0].v.i), a[1].v.f);
    return r;
}
const PPPortInfo pp_info_s3d_running_emitter_add = { "s3d_running_emitter_add", 0x8001D944u, "if", 'v', 32, pp_thunk_s3d_running_emitter_add, 'g' };
