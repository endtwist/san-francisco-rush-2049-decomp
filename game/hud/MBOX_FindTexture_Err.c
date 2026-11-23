/*
 * MBOX_FindTexture_Err — looks a texture name up in the loaded resource banks.
 *
 * For each loaded resource slot from lo to hi (clamped to the slot count lang) it binary-searches that slot's name table (texture_tabs) with
 * bsearch. On a hit it stores (entry index | slot << 10) in the s16 at out and returns the entry; on a miss it stores 0 and returns 0. err only
 * selects an error report that does nothing here.
 *
 * The name is a string compared directly; the bank's entries are the loader's NlTexture array (texture_tabs[i].first) searched with
 * nat_table_search. The entry is returned as a pointer into that array (callers outside this file take it as `void *`).
 *
 * ROM: 0x800B24EC (364 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_search.h"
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
    if (hi < 0 || hi >= lang.language)
        hi = (s8)(lang.language - 1);
    for (i = lo; i <= hi; i++) {
        const TextureBank *bank;

        if (!(s8)pp_res_slot_loaded_get(i))
            continue;
        bank = &NAT_AT(texture_tabs, i);
        found = nat_table_search(bank->first, (u32)bank->count, sizeof(NlTexture), name, texture_compare);
        if (found >= 0)
            break;
    }
    if (found < 0) {
        *out = 0;
        return NULL;
    }
    *out = (s16)(found | (i << 10));
    return &texture_tabs[i].first[found];
}
