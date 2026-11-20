/*
 * s3d_starting_emitter_add — MusyX 3D sound: queues an emitter to be
 * started.
 *
 * Finds or creates the emitter's group (at most 32) and inserts a 28-byte
 * node {next, value, four parameters, emitter} into the group's start queue,
 * loudest value first. Nodes come from the array at 0x8004FF28 (at most 32).
 * Returns 1, or 0 if the groups or nodes are full.
 *
 * ROM: 0x8001DA74 (404 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

s32 pp_s3d_starting_emitter_add(Emitter *object, f32 distance, f32 first, f32 second, f32 third, f32 fourth);

/* s3d_starting_emitter_add @ 0x8001DA74: queues `object` in its group's start list (the node goes after the entries whose distance value
 * is not smaller); 0 when the group table or the node pool is full. */
s32 pp_s3d_starting_emitter_add(Emitter *object, f32 distance, f32 first, f32 second, f32 third, f32 fourth)
{
    s32 i;
    arr_8004FDA0_t *group;
    arr_8004FF28_t *current;
    arr_8004FF28_t *head;
    arr_8004FF28_t *next;
    arr_8004FF28_t *node;
    for (i = 0; i < s3d.group_count; i++) {
        if (NAT_AT(arr_8004FDA0, i).identifier == object->group)
            break;
    }
    if (i == s3d.group_count) {
        if (s3d.group_count == 32)
            return 0;
        group = &NAT_AT(arr_8004FDA0, i);
        group->large = NULL;
        group->active = NULL;
        group->identifier = object->group;
        s3d.group_count++;
    }
    if (s3d.start_queue_count == 32)
        return 0;
    group = &NAT_AT(arr_8004FDA0, i);
    head = group->large;
    current = head;
    node = &NAT_AT(arr_8004FF28, s3d.start_queue_count);
    if (head != NULL) {
        next = current->next;
        while (next != NULL) {
            if (current->distance < distance)
                break;
            current = next;
            next = current->next;
        }
        node->next = next;
        current->next = node;
    } else {
        node->next = head;
        group->large = node;
    }
    node->distance = distance;
    node->first = first;
    node->second = second;
    node->third = third;
    node->fourth = fourth;
    node->object = object;
    s3d.start_queue_count++;
    return 1;
}

PPRet pp_thunk_s3d_starting_emitter_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_s3d_starting_emitter_add((Emitter *)nat_obj_at(NAT_SID_Emitter, a[0].v.i), a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f);
    return r;
}
const PPPortInfo pp_info_s3d_starting_emitter_add = { "s3d_starting_emitter_add", 0x8001DA74u, "ifffff", 'i', 32, pp_thunk_s3d_starting_emitter_add, 'g' };
