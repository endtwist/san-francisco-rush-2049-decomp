/*
 * model_part_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The records of a model list are the loader's NlModel objects at their N64 addresses; the state import leaves the table word as a token. The entry
 * decodes the records of the list (the id's index and below, or the list's count when that is more) from the words of the image into a host array,
 * lets the address map resolve the table word to it, and writes the record words the call changed back to the image.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "native/loaders/nl_objs.h"

s32 model_part_set(u16 id, s16 part, u16 value);

#define DC_MODEL_RECORD 88u

static void dc_model_decode(NlModel *m, const u8 *be)
{
    s32 k;
    u32 w;

#define BE32(p) (((u32)(p)[0] << 24) | ((u32)(p)[1] << 16) | ((u32)(p)[2] << 8) | (p)[3])
    memset(m, 0, sizeof *m);
    memcpy(m->name, be, 12);
    m->fmt = BE32(be + 12);
    w = BE32(be + 16);
    memcpy(&m->radius, &w, 4);
    m->spare = (u16)((be[20] << 8) | be[21]);
    m->nlevels = (s16)((be[22] << 8) | be[23]);
    for (k = 0; k < 4; k++) {
        const u8 *p = be + 24 + 16 * k;

        w = BE32(p + 4);
        m->level[k].tex = (u16)((p[0] << 8) | p[1]);
        m->level[k].flags = (u16)((p[2] << 8) | p[3]);
        memcpy(&m->level[k].dist, &w, 4);
        m->level[k].raw_dl = BE32(p + 8);
        m->level[k].raw_vtx = BE32(p + 12);
    }
#undef BE32
}

static void dc_model_encode(u8 *be, const NlModel *m)
{
    s32 k;
    u32 w;

#define PUT32(p, v) do { (p)[0] = (u8)((v) >> 24); (p)[1] = (u8)((v) >> 16); (p)[2] = (u8)((v) >> 8); (p)[3] = (u8)(v); } while (0)
    memcpy(be, m->name, 12);
    PUT32(be + 12, m->fmt);
    memcpy(&w, &m->radius, 4);
    PUT32(be + 16, w);
    be[20] = (u8)(m->spare >> 8);
    be[21] = (u8)m->spare;
    be[22] = (u8)((u16)m->nlevels >> 8);
    be[23] = (u8)m->nlevels;
    for (k = 0; k < 4; k++) {
        u8 *p = be + 24 + 16 * k;

        memcpy(&w, &m->level[k].dist, 4);
        p[0] = (u8)(m->level[k].tex >> 8);
        p[1] = (u8)m->level[k].tex;
        p[2] = (u8)(m->level[k].flags >> 8);
        p[3] = (u8)m->level[k].flags;
        PUT32(p + 4, w);
        PUT32(p + 8, m->level[k].raw_dl);
        PUT32(p + 12, m->level[k].raw_vtx);
    }
#undef PUT32
}

static PPRet dc_thunk_model_part_set(const PPArg *a)
{
    PPRet r;
    u16 id = (u16)a[0].v.i;
    model_tabs_t *list = &NAT_AT(model_tabs, id >> 10);
    NlModel *saved = list->ptr;
    u32 entries = (u32)(id & 1023) + 1;
    NlModel *records = NULL;
    u8 *before = NULL;
    u32 base = 0;
    u32 i, k;

    memset(&r, 0, sizeof r);
    if (list->count > 0 && (u32)list->count > entries)
        entries = (u32)list->count;
    if (list->ptr != NULL) {
        base = nat_map_n64(list->ptr);
        records = (NlModel *)calloc(entries, sizeof *records);
        before = (u8 *)calloc(entries, DC_MODEL_RECORD);
        for (i = 0; i < entries; i++) {
            for (k = 0; k < DC_MODEL_RECORD; k += 4) {
                u32 w = nt_rd32(base + i * DC_MODEL_RECORD + k);

                before[i * DC_MODEL_RECORD + k] = (u8)(w >> 24);
                before[i * DC_MODEL_RECORD + k + 1] = (u8)(w >> 16);
                before[i * DC_MODEL_RECORD + k + 2] = (u8)(w >> 8);
                before[i * DC_MODEL_RECORD + k + 3] = (u8)w;
            }
            dc_model_decode(&records[i], before + i * DC_MODEL_RECORD);
        }
        nat_foreign_add(base, entries * DC_MODEL_RECORD, records, entries * (u32)sizeof *records, DC_MODEL_RECORD, (u32)sizeof *records, "models");
        list->ptr = records;
    }
    r.i = (u32)model_part_set(id, (s16)a[1].v.i, (u16)a[2].v.i);
    if (records != NULL) {
        nat_foreign_remove(records);
        list->ptr = saved;
        for (i = 0; i < entries; i++) {
            u8 be[DC_MODEL_RECORD];

            memcpy(be, before + i * DC_MODEL_RECORD, DC_MODEL_RECORD);
            dc_model_encode(be, &records[i]);
            for (k = 0; k < DC_MODEL_RECORD; k += 4) {
                u32 w = ((u32)be[k] << 24) | ((u32)be[k + 1] << 16) | ((u32)be[k + 2] << 8) | be[k + 3];

                if (memcmp(be + k, before + i * DC_MODEL_RECORD + k, 4) != 0)
                    nt_wr32(base + i * DC_MODEL_RECORD + k, w);
            }
        }
        free(records);
        free(before);
    }
    return r;
}
const PPPortInfo dc_info_model_part_set = { "model_part_set", 0x8008B000u, "iii", 'i', 32, dc_thunk_model_part_set, 'g' };
