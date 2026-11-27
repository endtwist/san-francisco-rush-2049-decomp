/*
 * dc_models.h -- the model records of the loaded resource slots for the harness (dc-pre: dc_model_tabs_prepare();), for functions that look a model up by name.
 */
#ifndef DC_MODELS_H
#define DC_MODELS_H
#include "../tools/native/harness/nat_ser.h"
#include <stdlib.h>
#include "nat_thunk.h"
#include "native/loaders/nl_objs.h"
#include "dc_tex_banks.h"

/* the model records of the loaded resource slots (model_tabs[slot].ptr): an array of 0x58-byte OBHD records the state import leaves a token, a raw run or the bytes of the heap payload (no object) because no loader made it.
 * For every slot with a count the records are decoded here from the words of the case (name, format word, radius, level count) into a host array registered in the
 * address map as an array of 0x58-byte records, and the member is pointed at it (dc-pre: dc_model_tabs_prepare();). */
#define DC_MODEL_ENTRY_N64 0x58u
static inline void dc_model_tabs_prepare(void)
{
    unsigned slot, k;

    for (slot = 0; slot < sizeof model_tabs / sizeof model_tabs[0]; slot++) {
        u32 n64, i;
        s32 count = model_tabs[slot].count;
        NlModel *host;

        if (model_tabs[slot].ptr == NULL || count <= 0 || count > 4096 || !(nat_is_token(model_tabs[slot].ptr) || dc_in_raw(model_tabs[slot].ptr) || nat_obj_n64(model_tabs[slot].ptr) == 0))
            continue;
        n64 = nat_map_n64(model_tabs[slot].ptr);
        host = (NlModel *)calloc((size_t)count, sizeof *host);
        for (i = 0; i < (u32)count; i++) {
            u32 e = n64 + i * DC_MODEL_ENTRY_N64;

            for (k = 0; k < 12; k++)
                host[i].name[k] = (char)nt_rd8(e + k);
            host[i].fmt = nt_rd32(e + 0xC);
            host[i].spare = nt_rd16(e + 0x14);
            host[i].nlevels = (s16)nt_rd16(e + 0x16);
        }
        nat_foreign_add(n64, (u32)count * DC_MODEL_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_MODEL_ENTRY_N64, (u32)sizeof *host, "dc model bank");
        model_tabs[slot].ptr = host;
    }
}
#endif
