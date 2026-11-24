/*
 * model_part_set — sets a model part's value and marks it changed.
 *
 * `id` selects a model record (id >> 10 picks the list in model_tabs, id & 1023 the record). With part >= 0 and inside the record's part count
 * (nlevels) the part entry gets `value` and flag 0x8000 and 1 is returned; past the count it returns 0. With part < 0 every part gets `value`, but
 * the flag is set on the entry at the negative index each time (the original does this), and 1 is returned. The record is the loader's NlModel
 * (nl_objs.h); a part entry is a level (tex is the value, flags the changed flag).
 *
 * ROM: 0x8008B000 (216 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"

s32 model_part_set(u16 id, s16 part, u16 value);

/* Sets the value of part `part` of model record `id` and marks it changed (flag 0x8000), returning 1; 0 when `part` is past the record's part
 * count (nlevels). A part is a level of the model (its texture word `tex` is the value, `flags` the changed flag). With part < 0 every level of the
 * record gets the value, and the changed flag is set `nlevels` times on the entry the negative index names: for -1 that is the flags halfword of
 * the record header just before the first level (the original's behaviour, kept; an index below -1 reaches the previous record). */
s32 model_part_set(u16 id, s16 part, u16 value)
{
    NlModel *record = &NAT_AT(model_tabs, id >> 10).ptr[id & 1023];
    s32 i;

    if (part >= 0) {
        if (part >= record->nlevels)
            return 0;
        record->level[nat_index(part, 4, __LINE__)].tex = value;
        record->level[part].flags |= 32768;
    } else {
        for (i = 0; i < record->nlevels; i++) {
            record->level[nat_index(i, 4, __LINE__)].tex = value;
            if (part != -1)
                pp_fault("model_part_set: part index below -1", (u32)(s32)part);
            /* entry -1 of the level array is the 16 bytes before it: its flags halfword is the record header's halfword before the first level */
            record->name[10] = (char)((u8)record->name[10] | 0x80);
        }
    }
    return 1;
}
