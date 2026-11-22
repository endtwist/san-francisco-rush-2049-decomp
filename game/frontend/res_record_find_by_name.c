/*
 * res_record_find_by_name — finds a record by name in the loaded resource banks.
 *
 * Copies the name (16 characters at most; a missing name becomes the string at 0x80120E68), clamps the bank range first..last to the bank count
 * (byte 0x80140BDC), and for each loaded bank binary-searches its table of 88-byte records (0x801161F4). Returns (record index | bank << 10), or -1
 * when not found (complain only selects an error report that does nothing here).
 *
 * ROM: 0x80092E2C (436 bytes)
 * Native: the bank table is model_tabs[i] (record table address and count) and lang.unk_0_0 the bank count; the name arrives as `u8 *` into a window of its bytes (native/nat_buf.h), the search key is a local array; the strncpy / bsearch callees still take N64 addresses (nat_map_n64, nat_local_addr) and the comparison routine its ROM code address until they are converted. The null-name path copies "AAANULLOBJ" with the function's own code and is not verified by diffcheck (the key is not visible to the bsearch callee replay). A bank outside the 64 is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar);
s8 pp_res_slot_loaded_get(s32 arg0);

s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);

/* the N64 address of the record table of a bank (the search callee still takes it); 0 when the bank has none */
static u32 bank_addr(const model_tabs_t *tab) { return tab->ptr ? nat_map_n64(tab->ptr) : 0; }

/* The name (up to 16 characters; a null or empty name becomes "AAANULLOBJ", the string the original read from 0x80120E68) is copied into the
 * 88-byte search key with the strncpy callee, and every loaded bank (model_tabs[i]: the address of its table of 88-byte records and the record count;
 * lang.unk_0_0 is the bank count) is searched with the bsearch callee. The callees still take N64 addresses (nat_map_n64 / nat_local_addr) and
 * the comparison routine is passed as its ROM code address until they are converted. The result is the record index or'ed with the bank << 10, or
 * -1. A null or empty name copies the string with the function's own code, not through a callee: that path leaves the key where the harness
 * cannot show it to the bsearch callee, so only the strncpy path is verified by diffcheck. A bank outside the 64 is a fault (NAT_AT). */
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain)
{
    static const u8 null_name[] = "AAANULLOBJ";
    u8 key[88] = { 0 };
    s32 i;
    u32 found = 0;
    u32 key_addr = nat_local_bytes(key, sizeof key);

    (void)complain;
    if (name == NULL || name[0] == 0) {
        memcpy(key, null_name, sizeof null_name);
    } else {
        rom_strncpy(key_addr, nat_map_n64(name), 16);
    }
    if (first < 0) {
        first = 0;
    }
    if (last < 0 || last >= lang.unk_0_0) {
        last = (s8)(lang.unk_0_0 - 1);
    }
    for (i = first; i <= last; i++) {
        if ((s8)pp_res_slot_loaded_get(i) == 0) {
            continue;
        }
        found = pp_bsearch(key_addr, bank_addr(&NAT_AT(model_tabs, i)), (u32)NAT_AT(model_tabs, i).count, 88u, 0x80095120u);
        if (found != 0) {
            break;
        }
    }
    nat_local_release(key);
    if (found == 0) {
        return -1;
    }
    return ((s32)(found - bank_addr(&model_tabs[i])) / 88) | (i << 10);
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
