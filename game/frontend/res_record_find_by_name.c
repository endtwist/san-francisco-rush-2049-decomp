/*
 * res_record_find_by_name — finds a record by name in the loaded resource banks.
 *
 * Copies the name (16 characters at most; a missing name becomes the string at 0x80120E68), clamps the bank range first..last to the bank count
 * (byte 0x80140BDC), and for each loaded bank binary-searches its table of 88-byte records (0x801161F4). Returns (record index | bank << 10), or -1
 * when not found (complain only selects an error report that does nothing here).
 *
 * ROM: 0x80092E2C (436 bytes)
 * Native: the bank table is model_tabs[i] (record table address and count) and lang.unk_0_0 the bank count; the name arrives as `u8 *` into a window of its bytes (native/nat_buf.h), the search key is a local array; strncpy is the native libc function; the bank's records are the loader's NlModel array and the search is nat_table_search (the bsearch callee's steps on record indexes, the 15-character name compare on NlModel.name and the word after it). A bank outside the 64 is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_search.h"
#include "rom_calls.h"
u8 *pp_strncpy(u8 *dest, const u8 *src, u32 n);
s8 pp_res_slot_loaded_get(s32 arg0);

s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);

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

/* The name (up to 16 characters; a null or empty name becomes "AAANULLOBJ", the string the original read from 0x80120E68) is copied into the
 * 88-byte search key with the strncpy callee, and every loaded bank (model_tabs[i]: its table of records and the record count;
 * lang.unk_0_0 is the bank count) is searched for it. The result is the record index or'ed with the bank << 10, or
 * -1. A bank outside the 64 is a fault (NAT_AT). */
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
    if (last < 0 || last >= lang.unk_0_0) {
        last = (s8)(lang.unk_0_0 - 1);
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

PPRet pp_thunk_res_record_find_by_name(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    const u8 *name = NULL;

    if (a[0].v.i) {
        name = nat_win_open(&w, a[0].v.i, 32);
        nat_win_map(&w);
    }
    r.i = (u32)pp_res_record_find_by_name(name, (s8)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i);
    if (a[0].v.i) {
        nat_win_unmap(&w);
        nat_win_close(&w);
    }
    return r;
}
const PPPortInfo pp_info_res_record_find_by_name = { "res_record_find_by_name", 0x80092E2Cu, "iiii", 'i', 32, pp_thunk_res_record_find_by_name, 'g' };
