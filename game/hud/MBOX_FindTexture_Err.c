/*
 * MBOX_FindTexture_Err — looks a texture name up in the loaded resource banks.
 *
 * Copies name to the stack and, for each loaded resource slot from lo to hi (clamped to the slot count byte 0x80140BDC), binary-searches that
 * slot's name table (0x80151AE8, 8 bytes per slot) with bsearch. On a hit it stores (entry index | slot << 10) in the s16 at out and returns the
 * entry (36 bytes each); on a miss it stores 0 and returns 0. err only selects an error report that does nothing here.
 *
 * ROM: 0x800B24EC (364 bytes)
 * Native: the name is a string at an N64 address (ROM data); the key copy is the frame slot of the unconverted port (40-byte frame, offset 0;
 * audio/nat_frame.h) because strcpy and bsearch are registry calls on addresses. The id goes out through `out`, which the thunk stores into the
 * halfword the caller named; the entry is returned as a pointer the address map knows (a token for bank data outside the model).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar);
s8 pp_res_slot_loaded_get(s32 arg0);

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err)
{
    s32 i;
    u32 found = 0;
    u32 key = nat_map_n64(NAT_FRAME_SLOT(40, 0));

    (void)err;
    rom_strcpy(key, nat_map_n64(name));
    if (lo < 0)
        lo = 0;
    if (hi < 0 || hi >= lang.unk_0_0)
        hi = (s8)(lang.unk_0_0 - 1);
    for (i = lo; i <= hi; i++) {
        if (!(s8)pp_res_slot_loaded_get(i))
            continue;
        found = pp_bsearch(key, nat_map_n64(NAT_AT(arr_80151AE8, i).first), (u32)arr_80151AE8[i].count, 36, 0x8009508Cu);
        if (found != 0)
            break;
    }
    if (found == 0) {
        *out = 0;
        return NULL;
    }
    *out = (s16)(((s32)(found - nat_map_n64(arr_80151AE8[i].first)) / 36) | (i << 10));
    return nat_map_host(found);
}

PPRet pp_thunk_MBOX_FindTexture_Err(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 id = 0;
    void *entry = pp_MBOX_FindTexture_Err((const char *)nat_ptr(a[0].v.i), &id, (s8)a[2].v.i, (s8)a[3].v.i, (s32)a[4].v.i);
    nat_store_u16(a[1].v.i, (u16)id);
    r.i = nat_map_n64(entry);
    return r;
}
const PPPortInfo pp_info_MBOX_FindTexture_Err = { "MBOX_FindTexture_Err", 0x800B24ECu, "iiiii", 'i', 32, pp_thunk_MBOX_FindTexture_Err, 'g' };
