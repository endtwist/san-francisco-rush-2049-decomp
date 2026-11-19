/*
 * model_part_set — sets a model part's value and marks it changed.
 *
 * `id` selects an 88-byte model record (id >> 10 picks the list in 0x801161F4,
 * id & 1023 the record). With part >= 0 and inside the record's part count (s16
 * at +22) the 16-byte part entry gets `value` and flag 0x8000 and 1 is returned;
 * past the count it returns 0. With part < 0 every part gets `value`, but the
 * flag is set on the entry at the negative index each time (the original does
 * this), and 1 is returned.
 *
 * ROM: 0x8008B000 (216 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "thunk_words.h"

/* A model record: 88 bytes, a header (the part count s16 at +22) and four 16-byte part entries from +24. The fields are in host order; `raw` keeps
 * the bytes of an entry that nothing here reads. The resource loader owns these records in the end state (it registers the array of a list with
 * nat_foreign_add); the thunk does the same for the list the call uses. */
typedef struct ModelPartEntry {
    u16 value;
    u16 flags;
    u8 raw[12];
} ModelPartEntry;

typedef struct ModelPartRec {
    u8 head[22];
    s16 count;
    ModelPartEntry part[4];
} ModelPartRec;

s32 model_part_set(u16 id, s16 part, u16 value);

/* Sets the value of part `part` of model record `id` and marks it changed (flag 0x8000), returning 1; 0 when `part` is past the record's part
 * count. With part < 0 every part of the record gets the value, and the changed flag is set `count` times on the entry the negative index names:
 * for -1 that is the halfword at +10 of the record header (the ROM's behaviour, kept; an index below -1 reaches the previous record). */
s32 model_part_set(u16 id, s16 part, u16 value)
{
    ModelPartRec *record = (ModelPartRec *)nat_map_host(nat_map_n64(NAT_AT(model_tabs, id >> 10).ptr)) + (id & 1023);
    s32 i;

    if (part >= 0) {
        if (part >= record->count)
            return 0;
        record->part[nat_index(part, 4, __LINE__)].value = value;
        record->part[part].flags |= 32768;
    } else {
        for (i = 0; i < record->count; i++) {
            record->part[nat_index(i, 4, __LINE__)].value = value;
            if (part != -1)
                pp_fault("model_part_set: part index below -1", (u32)(s32)part);
            /* entry -1 of the part array is the 16 bytes before it: its flags halfword is the header halfword at +10 */
            {
                u16 flags = (u16)((record->head[10] << 8) | record->head[11]);

                flags |= 32768;
                record->head[10] = (u8)(flags >> 8);
                record->head[11] = (u8)flags;
            }
        }
    }
    return 1;
}

static void record_fill(void *host, const u8 *be)
{
    ModelPartRec *m = (ModelPartRec *)host;
    s32 k;

    memcpy(m->head, be, 22);
    m->count = (s16)((be[22] << 8) | be[23]);
    for (k = 0; k < 4; k++) {
        const u8 *p = be + 24 + 16 * k;

        m->part[k].value = (u16)((p[0] << 8) | p[1]);
        m->part[k].flags = (u16)((p[2] << 8) | p[3]);
        memcpy(m->part[k].raw, p + 4, 12);
    }
}

static void record_spill(u8 *be, const void *host)
{
    const ModelPartRec *m = (const ModelPartRec *)host;
    s32 k;

    memcpy(be, m->head, 22);
    be[22] = (u8)((u16)m->count >> 8);
    be[23] = (u8)m->count;
    for (k = 0; k < 4; k++) {
        u8 *p = be + 24 + 16 * k;

        p[0] = (u8)(m->part[k].value >> 8);
        p[1] = (u8)m->part[k].value;
        p[2] = (u8)(m->part[k].flags >> 8);
        p[3] = (u8)m->part[k].flags;
        memcpy(p + 4, m->part[k].raw, 12);
    }
}

PPRet pp_thunk_model_part_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u16 id = (u16)a[0].v.i;
    const model_tabs_t *list = &NAT_AT(model_tabs, id >> 10);
    u32 entries = (u32)(id & 1023) + 1;
    ThunkArray records;
    int have = 0;

    if (list->count > 0 && (u32)list->count > entries)
        entries = (u32)list->count;
    if (list->ptr != 0) {
        thunk_array_load(&records, nat_map_n64(list->ptr), entries, 88, sizeof(ModelPartRec), record_fill, record_spill);
        have = 1;
    }
    r.i = (u32)model_part_set(id, (s16)a[1].v.i, (u16)a[2].v.i);
    if (have)
        thunk_array_store(&records);
    return r;
}
const PPPortInfo pp_info_model_part_set = { "model_part_set", 0x8008B000u, "iii", 'i', 32, pp_thunk_model_part_set, 'g' };
