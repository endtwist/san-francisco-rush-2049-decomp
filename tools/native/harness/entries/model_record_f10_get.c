/*
 * model_record_f10_get -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The records of a model list are loader objects at their N64 addresses; a state imported from an image has them as words. When the call reads one,
 * the entry makes the records the loader would have (the radius word of each, one past the count as well, so that a boundary index does not reach
 * beyond them) and lets the address map resolve the table word to them.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "native/loaders/nl_objs.h"

f32 model_record_f10_get(s32 arg0);

static PPRet dc_thunk_model_record_f10_get(const PPArg *a)
{
    PPRet r;
    s32 arg0 = (s32)a[0].v.i;
    s32 idx = arg0 >> 10;
    NlModel *records = NULL;
    u32 base = 0;
    s32 count = 0;
    s32 i;

    memset(&r, 0, sizeof r);
    if (idx >= 0 && idx < 64 && model_tabs[idx].count > 0) {
        base = model_tabs[idx].ptr ? nat_map_n64(model_tabs[idx].ptr) : 0;
        count = model_tabs[idx].count > 1024 ? 1024 : model_tabs[idx].count;
        records = (NlModel *)calloc((size_t)count + 1, sizeof *records);
        for (i = 0; i <= count; i++) {
            u32 w = nat_peek_u32(base + 88u * (u32)i + 16u);

            memcpy(&records[i].radius, &w, sizeof w);
        }
        nat_foreign_add(base, 88u * (u32)count, records, (u32)count * (u32)sizeof *records, 88u, (u32)sizeof *records, "models");
        model_tabs[idx].ptr = records;
    }
    r.f = model_record_f10_get(arg0);
    if (records != NULL) {
        nat_foreign_remove(records);
        model_tabs[idx].ptr = (NlModel *)nat_map_host(base);
        free(records);
    }
    return r;
}
const PPPortInfo dc_info_model_record_f10_get = { "model_record_f10_get", 0x800ABB58u, "i", 'f', 32, dc_thunk_model_record_f10_get, 'g' };
