/*
 * sndBSearch — MusyX: generic binary search.
 *
 * Searches `count` elements of `size` bytes from `base` for `key`, calling
 * the comparator `compare(key, element)` (negative means search lower).
 * Returns the matching element, or NULL if there is none.
 *
 * The comparator of the ROM is a code address; its static targets are the five
 * comparators of the sound data (tools/native/dispatch_sites.tsv), which the
 * callers now pass as functions (musyx_search.h). The registry thunk names
 * them by the ROM address it is given.
 *
 * ROM: 0x8001E864 (204 bytes)
 * dc-direct: 0x80016BF8=audio/musyx/snd_macro_id_compare.c, 0x80016CE0=audio/musyx/data_sdir_compare.c, 0x80016E40=audio/musyx/data_entry_compare.c, 0x80016F58=audio/musyx/data_layer_compare.c, 0x80017018=audio/musyx/data_fx_compare.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_search.h"

/* the id of an entry of the curve, keymap, macro and layer tables (each starts with a payload word and the id halfword after it) against the key */
s32 snd_entry_id_compare(const void *key, const void *element)
{
    return (s32)*(const u16 *)key - (s32)((const CurveEntry *)element)->id;
}

s32 snd_sdir_compare(const void *key, const void *element)
{
    return (s32)*(const u16 *)key - (s32)((const SampleRecord *)element)->identifier;
}

s32 snd_fx_compare(const void *key, const void *element)
{
    return (s32)*(const u16 *)key - (s32)((const FxDescriptor *)element)->key;
}

void *pp_sndBSearch(const void *key, const void *base, s32 count, s32 size, SndCompare compare)
{
    s32 low;
    s32 high;
    s32 middle;
    s32 result;
    const u8 *element;
    if (count != 0) {
        low = 1;
        high = count;
        do {
            middle = (low + high) >> 1;
            element = (const u8 *)base + (u32)(size * (middle - 1));
            result = compare(key, element);
            if (result == 0) {
                return (void *)element;
            }
            if (result < 0) {
                high = middle - 1;
            } else {
                low = middle + 1;
            }
        } while (high >= low);
    }
    return NULL;
}

/* The thunk: the key and the table are given by N64 address (a key record of the entry comparators starts 4 bytes before its id), the
 * comparator by the ROM address of the comparator it names. */
PPRet pp_thunk_sndBSearch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 key = a[0].v.i;
    SndCompare compare = NULL;
    void *found;
    switch (a[4].v.i) {
    case 0x80016BF8u:
    case 0x80016E40u:
    case 0x80016F58u:
        compare = snd_entry_id_compare;
        key += 4u;
        break;
    case 0x80016CE0u:
        compare = snd_sdir_compare;
        break;
    case 0x80017018u:
        compare = snd_fx_compare;
        break;
    }
    if (compare == NULL)
        return r;
    found = pp_sndBSearch(nat_ptr(key), nat_ptr(a[1].v.i), (s32)a[2].v.i, (s32)a[3].v.i, compare);
    r.i = found != NULL ? nat_map_n64(found) : 0;
    return r;
}
const PPPortInfo pp_info_sndBSearch = { "sndBSearch", 0x8001E864u, "iiiii", 'i', 32, pp_thunk_sndBSearch, 'g' };
