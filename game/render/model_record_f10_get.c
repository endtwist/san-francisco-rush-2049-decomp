/*
 * model_record_f10_get — reads the float at offset 16 of a model record.
 *
 * `arg0` selects the record as in model_part_set (list = arg0 >> 10, below the
 * list count byte 0x80140BDC; index = arg0 & 1023 below that list's count).
 * Returns 0.0 for an out-of-range id.
 *
 * ROM: 0x800ABB58 (120 bytes)
 * Native: the list is model_tabs[list] (checked), its records are the loader's NlModel records (OBHD, 88 bytes) and the float is the
 * bounding radius; the table word stays an address value outside the call (the thunk makes the records the loader would have).
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"

f32 model_record_f10_get(s32 arg0);

/* model_record_f10_get @ 0x800ABB58 */
f32 model_record_f10_get(s32 arg0)
{
    s32 idx = arg0 >> 10;
    s32 sub;
    const model_tabs_t *e;

    if (idx >= lang.unk_0_0)
        return 0.0f;
    e = &NAT_AT(model_tabs, idx);
    sub = arg0 & 1023;
    if (sub >= e->count)
        return 0.0f;
    return e->ptr[sub].radius;
}

PPRet pp_thunk_model_record_f10_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 arg0 = (s32)a[0].v.i;
    s32 idx = arg0 >> 10;
    NlModel *models = NULL;
    u32 base = 0;
    s32 count = 0;

    /* The records of a list are loader objects at their N64 addresses; a state imported from an image has them as words. When the
     * call will read one, the thunk makes the records the loader would have (the radius word) and lets the address map resolve the
     * table word to them. */
    if (idx >= 0 && idx < 64 && model_tabs[idx].count > 0) {   /* the records exist whether or not the list is open: an out-of-range id must not reach them */
        base = model_tabs[idx].ptr ? nat_map_n64(model_tabs[idx].ptr) : 0;
        count = model_tabs[idx].count > 1024 ? 1024 : model_tabs[idx].count;
        models = (NlModel *)calloc((size_t)count + 1, sizeof *models);       /* one record past the count, read from the image: a boundary index must not reach it */
        for (s32 i = 0; i <= count; i++) {
            u32 w = nat_peek_u32(base + 88u * (u32)i + 16u);
            memcpy(&models[i].radius, &w, sizeof w);
        }
        nat_foreign_add(base, 88u * (u32)count, models, (u32)count * (u32)sizeof *models, 88u, (u32)sizeof *models, "models");
        model_tabs[idx].ptr = models;
    }
    r.f = model_record_f10_get(arg0);
    if (models != NULL) {
        nat_foreign_remove(models);
        model_tabs[idx].ptr = (NlModel *)nat_map_host(base);
        free(models);
    }
    return r;
}
const PPPortInfo pp_info_model_record_f10_get = { "model_record_f10_get", 0x800ABB58u, "i", 'f', 32, pp_thunk_model_record_f10_get, 'g' };
