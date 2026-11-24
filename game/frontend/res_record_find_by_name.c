/*
 * res_record_find_by_name — finds a record by name in the loaded resource banks.
 *
 * Copies the name (16 characters at most; a missing or empty name becomes "AAANULLOBJ"), clamps the bank range first..last to the bank count
 * (lang.language) and binary-searches the table of records (NlModel, model_tabs[bank]) of every loaded bank in it. Returns (record index | bank <<
 * 10), or -1 when not found (complain only selected an error report that does nothing here). A bank outside the 64 of model_tabs is a fault.
 *
 * ROM: 0x80092E2C (436 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_search.h"
u8 *pp_strncpy(u8 *dest, const u8 *src, u32 n);
s8 pp_res_slot_loaded_get(s32 arg0);

/* The record's 16-character name: the 12 bytes of NlModel.name, then the four bytes of the word that follows them (the name of 13 to 16 characters runs on
 * into it; the loader keeps that word as a value, its bytes are the characters in big-endian order). */
static void model_name(const NlModel *m, char out[16])
{
    memcpy(out, m->name, 12);
    out[12] = (char)(m->fmt >> 24);
    out[13] = (char)(m->fmt >> 16);
    out[14] = (char)(m->fmt >> 8);
    out[15] = (char)m->fmt;
}

/* the name compare of at most 15 characters between the key and a record */
static s32 model_compare(const void *key, const void *element)
{
    char name[16];

    model_name((const NlModel *)element, name);
    return strncmp((const char *)key, name, 15);
}

/* The name (up to 16 characters; a null or empty name becomes "AAANULLOBJ") is copied into the 88-byte search key, and every loaded bank
 * (model_tabs[i]: its table of records and the record count; lang.language is the bank count) is searched for it. The result is the record
 * index or'ed with the bank << 10, or -1. */
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain)
{
    static const u8 null_name[] = "AAANULLOBJ";
    u8 key[88] = { 0 };
    s32 i;
    s32 found = -1;

    (void)complain;
    if (name == NULL || name[0] == 0) {
        memcpy(key, null_name, sizeof null_name);
    } else {
        pp_strncpy(key, name, 16);
    }
    if (first < 0) {
        first = 0;
    }
    if (last < 0 || last >= lang.language) {
        last = (s8)(lang.language - 1);
    }
    for (i = first; i <= last; i++) {
        const model_tabs_t *bank;

        if ((s8)pp_res_slot_loaded_get(i) == 0) {
            continue;
        }
        bank = &NAT_AT(model_tabs, i);
        if (bank->ptr == NULL) {
            continue;
        }
        found = nat_table_search(bank->ptr, (u32)bank->count, sizeof(NlModel), key, model_compare);
        if (found >= 0) {
            break;
        }
    }
    if (found < 0) {
        return -1;
    }
    return found | (i << 10);
}
