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
 * Native: the record is the loader's NlModel (nl_objs.h) of the list's array: the part count is nlevels, a part entry is a level (tex is the
 * value, flags the changed flag). The thunk gives the call a foreign NlModel array made from the image words of the list, as the loader would.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "thunk_words.h"

s32 model_part_set(u16 id, s16 part, u16 value);

/* Sets the value of part `part` of model record `id` and marks it changed (flag 0x8000), returning 1; 0 when `part` is past the record's part
 * count (nlevels). A part is a level of the model (its texture word `tex` is the value, `flags` the changed flag). With part < 0 every level of the
 * record gets the value, and the changed flag is set `nlevels` times on the entry the negative index names: for -1 that is the halfword at +10 of
 * the record header (bits 15 of the byte at +10: the ROM's behaviour, kept; an index below -1 reaches the previous record). */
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
            /* entry -1 of the level array is the 16 bytes before it: its flags halfword is the header halfword at +10 */
            record->name[10] = (char)((u8)record->name[10] | 0x80);
        }
    }
    return 1;
}

/* the thunk's view of one OBHD record (88 bytes, big-endian) as the loader's NlModel */
static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void put32(u8 *p, u32 w) { p[0] = (u8)(w >> 24); p[1] = (u8)(w >> 16); p[2] = (u8)(w >> 8); p[3] = (u8)w; }

static void record_fill(void *host, const u8 *be)
{
    NlModel *m = (NlModel *)host;
    s32 k;

    memset(m, 0, sizeof *m);
    memcpy(m->name, be, 12);
    m->fmt = be32(be + 12);
    {
        u32 w = be32(be + 16);

        memcpy(&m->radius, &w, 4);
    }
    m->unk_14 = (u16)((be[20] << 8) | be[21]);
    m->nlevels = (s16)((be[22] << 8) | be[23]);
    for (k = 0; k < 4; k++) {
        const u8 *p = be + 24 + 16 * k;
        u32 d = be32(p + 4);

        m->level[k].tex = (u16)((p[0] << 8) | p[1]);
        m->level[k].flags = (u16)((p[2] << 8) | p[3]);
        memcpy(&m->level[k].dist, &d, 4);
        m->level[k].raw_dl = be32(p + 8);
        m->level[k].raw_vtx = be32(p + 12);
    }
}

static void record_spill(u8 *be, const void *host)
{
    const NlModel *m = (const NlModel *)host;
    s32 k;

    memcpy(be, m->name, 12);
    put32(be + 12, m->fmt);
    {
        u32 w;

        memcpy(&w, &m->radius, 4);
        put32(be + 16, w);
    }
    be[20] = (u8)(m->unk_14 >> 8);
    be[21] = (u8)m->unk_14;
    be[22] = (u8)((u16)m->nlevels >> 8);
    be[23] = (u8)m->nlevels;
    for (k = 0; k < 4; k++) {
        u8 *p = be + 24 + 16 * k;
        u32 d;

        memcpy(&d, &m->level[k].dist, 4);
        p[0] = (u8)(m->level[k].tex >> 8);
        p[1] = (u8)m->level[k].tex;
        p[2] = (u8)(m->level[k].flags >> 8);
        p[3] = (u8)m->level[k].flags;
        put32(p + 4, d);
        put32(p + 8, m->level[k].raw_dl);
        put32(p + 12, m->level[k].raw_vtx);
    }
}

PPRet pp_thunk_model_part_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u16 id = (u16)a[0].v.i;
    model_tabs_t *list = &NAT_AT(model_tabs, id >> 10);
    NlModel *saved = list->ptr;
    u32 entries = (u32)(id & 1023) + 1;
    ThunkArray records;
    int have = 0;

    if (list->count > 0 && (u32)list->count > entries)
        entries = (u32)list->count;
    if (list->ptr != 0) {
        list->ptr = (NlModel *)thunk_array_load(&records, nat_map_n64(list->ptr), entries, 88, sizeof(NlModel), record_fill, record_spill);
        have = 1;
    }
    r.i = (u32)model_part_set(id, (s16)a[1].v.i, (u16)a[2].v.i);
    if (have) {
        list->ptr = saved;
        thunk_array_store(&records);
    }
    return r;
}
const PPPortInfo pp_info_model_part_set = { "model_part_set", 0x8008B000u, "iii", 'i', 32, pp_thunk_model_part_set, 'g' };
