/*
 * res_palette_find — finds a named resource in the loaded resource banks (the
 * name does not match).
 *
 * Despite the name nothing is loaded. It copies `name` to a local buffer,
 * clamps the bank range to lo..hi (hi defaults to the last bank, count at
 * 0x80140BDC) and, for each bank that is loaded, binary-searches its sorted
 * 24-byte entries (base and count at 0x80138670 + bank * 8) for the name.
 * Returns the entry address and stores the id (entry index | bank << 10) in
 * the u16 at `out`; if there is no match returns 0 and stores 0. Callers use
 * the entry's data pointer (+20).
 *
 * ROM: 0x800B0F68 (364 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "nat_frame.h"
#include <assert.h>
#include "rom_calls.h"

void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);

/* Finds `name` in the loaded palette banks. The name is copied into a 32-byte key buffer (the frame of the unconverted port: the
 * copy and the search are libc routines that are not converted yet and work on addresses) and each loaded bank is searched with
 * bsearch over its 24-byte entries, comparing with the name comparator (ROM 0x8009508C, passed as the code address the callee
 * takes). Returns the entry (a token for the callee's address: the entries are bank data outside the native model) and stores
 * the id (entry index | bank << 10) in *out, or returns NULL and stores 0. */
void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi)
{
    s32 i;
    u32 found = 0;
    u32 key = nat_map_n64(NAT_FRAME_SLOT(32, 0));
    rom_strcpy(key, nat_map_n64(name));
    if (lo < 0)
        lo = 0;
    if (hi < 0 || hi >= lang.unk_0_0)
        hi = (s8)(lang.unk_0_0 - 1);
    assert(hi < (s32)(sizeof arr_80138670 / sizeof arr_80138670[0]));
    for (i = lo; i <= hi; i++) {
        if ((s8)res_slot_loaded_get(i) == 0)
            continue;
        found = rom_bsearch(key, arr_80138670[i].pal, (u32)arr_80138670[i].count, 24, 0x8009508Cu);
        if (found != 0)
            break;
    }
    if (found == 0) {
        *out = 0;
        return NULL;
    }
    *out = (u16)(pp_div_s32((s32)(found - arr_80138670[i].pal), 24) | (i << 10));
    return nat_map_host(found);
}

/* The result id goes to a halfword of the caller's frame or of a state word: the thunk takes it in a local and stores it. */
static void res_palette_out_store(u32 n64, u16 v)
{
    u32 base = n64 & ~3u;
    u32 word = ((n64 & 0x1FFFFFFFu) >= 0x800000u) ? *nat_cell(base) : nat_peek_u32(base);
    word = (n64 & 2u) ? ((word & 0xFFFF0000u) | v) : ((word & 0xFFFFu) | ((u32)v << 16));
    if ((n64 & 0x1FFFFFFFu) >= 0x800000u)
        *nat_cell(base) = word;
    else
        nat_poke_u32(base, word);
}

PPRet pp_thunk_res_palette_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u16 id = 0;
    void *entry = pp_res_palette_find((const char *)nat_ptr(a[0].v.i), &id, (s8)a[2].v.i, (s8)a[3].v.i);
    res_palette_out_store(a[1].v.i, id);
    r.i = nat_map_n64(entry);
    return r;
}
const PPPortInfo pp_info_res_palette_find = { "res_palette_find", 0x800B0F68u, "iiii", 'i', 32, pp_thunk_res_palette_find, 'g' };
