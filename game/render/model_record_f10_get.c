/*
 * model_record_f10_get — reads the bounding radius of a model record.
 *
 * `arg0` selects the record as in model_part_set (list = arg0 >> 10, below the list count; index = arg0 & 1023 below that list's count). Returns
 * 0.0 for an out-of-range id. The list is model_tabs[list] (checked) and its records are the loader's NlModel records; the float is the bounding
 * radius.
 *
 * ROM: 0x800ABB58 (120 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/loaders/nl_objs.h"

f32 model_record_f10_get(s32 arg0)
{
    s32 idx = arg0 >> 10;
    s32 sub;
    const model_tabs_t *e;

    if (idx >= lang.language)
        return 0.0f;
    e = &ARRAY_AT(model_tabs, idx);
    sub = arg0 & 1023;
    if (sub >= e->count)
        return 0.0f;
    return e->ptr[sub].radius;
}
