/*
 * dc_placement.h -- the placement object table of a recorded image (dc-pre of race_car_object_hit_test and race_frame: tools/native/dc_headers.tsv).
 *
 * venue_placements_spawn keeps the object made for each placement key in a table (placement_object); the original overwrote the key word with the
 * object's address instead, so a recorded image holds the address, or 0, in key word i. The table is made from those words: the Target record at an
 * address word, NULL for any other.
 */
#ifndef DC_PLACEMENT_H
#define DC_PLACEMENT_H
#include <stdlib.h>
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "physics/venue_native.h"
#include "core/test/rdram_mirror.h"

static inline void dc_placement_objects_import(s32 count)
{
    Target **objects = (Target **)calloc((size_t)(count > 0 ? count : 1), sizeof(Target *));
    u32 keys = level.placement_keys != NULL ? nat_map_n64(level.placement_keys) : 0;

    for (s32 i = 0; keys != 0 && i < count; i++) {
        u32 key = nat_peek_u32(keys + (u32)i * 4u);

        /* a key the original did not overwrite is no address: no object was made for it */
        objects[i] = (key & ~(GC_RDRAM_SIZE - 1u)) == GC_KSEG0(0) ? (Target *)nat_obj_at(NAT_SID_Target, key) : NULL;
    }
    placement_objects_set(objects, count);
}
#endif
