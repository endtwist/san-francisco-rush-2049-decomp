/*
 * model_record_f10_get — reads the float at offset 16 of a model record.
 *
 * `arg0` selects the record as in model_part_set (list = arg0 >> 10, below the
 * list count; index = arg0 & 1023 below that list's count).
 * Returns 0.0 for an out-of-range id.
 *
 * ROM: 0x800ABB58 (120 bytes)
 * Native: the list is model_tabs[list] (checked), its records are the loader's NlModel records (OBHD, 88 bytes) and the float is the
 * bounding radius; the table word stays an address value outside the call (the thunk makes the records the loader would have).
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"

f32 model_record_f10_get(s32 arg0)
{
    s32 idx = arg0 >> 10;
    s32 sub;
    const model_tabs_t *e;

    if (idx >= lang.language)
        return 0.0f;
    e = &NAT_AT(model_tabs, idx);
    sub = arg0 & 1023;
    if (sub >= e->count)
        return 0.0f;
    return e->ptr[sub].radius;
}
