/*
 * MBOX_FindTexture_Err — looks a texture name up in the loaded resource banks.
 *
 * Copies name to the stack and, for each loaded resource slot from lo to hi (clamped to the slot count byte 0x80140BDC), binary-searches that
 * slot's name table (0x80151AE8, 8 bytes per slot) with bsearch. On a hit it stores (entry index | slot << 10) in the s16 at out and returns the
 * entry (36 bytes each); on a miss it stores 0 and returns 0. err only selects an error report that does nothing here.
 *
 * ROM: 0x800B24EC (364 bytes)
 * Native: the name is a string (ROM data), compared directly (the original's copy of it on its stack frame is not needed); the bank's entries are
 * the loader's NlTexture array (arr_80151AE8[i].first) searched with nat_table_search. The id goes out through `out`, which the thunk stores into the
 * halfword the caller named; the entry is returned as a pointer into that array (callers outside this file take it as `void *`).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_search.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
s8 pp_res_slot_loaded_get(s32 arg0);

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);

/* The text the string compare sees at a directory entry: the 16 bytes of NlTexture.name, and when the name has no end inside them the bytes that follow
 * (width, height, size, format and palette halfword, in the big-endian order of the entry), up to the image pointer; the compare ends at the first
 * zero byte on either side. */
static s32 texture_compare(const void *key, const void *element)
{
    const NlTexture *t = (const NlTexture *)element;
    char text[25];

    memcpy(text, t->name, 16);
    text[16] = (char)(t->width >> 8);
    text[17] = (char)t->width;
    text[18] = (char)(t->height >> 8);
    text[19] = (char)t->height;
    text[20] = (char)t->siz;
    text[21] = (char)t->fmt;
    text[22] = (char)((u16)t->palette >> 8);
    text[23] = (char)t->palette;
    text[24] = 0;
    return strcmp((const char *)key, text);
}

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err)
{
    s32 i;
    s32 found = -1;

    (void)err;
    if (lo < 0)
        lo = 0;
    if (hi < 0 || hi >= lang.unk_0_0)
        hi = (s8)(lang.unk_0_0 - 1);
    for (i = lo; i <= hi; i++) {
        const arr_80151AE8_t *bank;

        if (!(s8)pp_res_slot_loaded_get(i))
            continue;
        bank = &NAT_AT(arr_80151AE8, i);
        found = nat_table_search(bank->first, (u32)bank->count, sizeof(NlTexture), name, texture_compare);
        if (found >= 0)
            break;
    }
    if (found < 0) {
        *out = 0;
        return NULL;
    }
    *out = (s16)(found | (i << 10));
    return &arr_80151AE8[i].first[found];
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
