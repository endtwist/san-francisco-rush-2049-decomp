/*
 * sndBSearch — MusyX: generic binary search.
 *
 * Searches `count` elements of `size` bytes from `base` for `key`, calling
 * the comparator `compare(key, element)` (negative means search lower).
 * Returns the matching element, or 0 if there is none.
 *
 * The comparator is a ROM code address. Its static targets are the five
 * comparators of the sound data (tools/native/dispatch_sites.tsv: the callers
 * pass the literals 0x80016BF8, 0x80016CE0, 0x80016E40, 0x80016F58 and
 * 0x80017018); the search calls the one the address names directly.
 *
 * ROM: 0x8001E864 (204 bytes)
 * dc-direct: 0x80016BF8=audio/musyx/snd_macro_id_compare.c, 0x80016CE0=audio/musyx/data_sdir_compare.c, 0x80016E40=audio/musyx/data_entry_compare.c, 0x80016F58=audio/musyx/data_layer_compare.c, 0x80017018=audio/musyx/data_fx_compare.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_idx.h"

u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

s32 pp_snd_macro_id_compare(u32 left, u32 right);
s32 pp_data_sdir_compare(const unk_80042648_t *left, const SampleRecord *right);
s32 pp_data_entry_compare(u32 left, u32 right);
s32 pp_data_fx_compare(const unk_800426A0_t *left, const FxDescriptor *right);

/* the part of a layer record the layer comparator reads (data_layer_compare.c): the record is big-endian resource data */
typedef struct LayerKey {
    u32 head;
    u16 key;
} LayerKey;
s32 pp_data_layer_compare(const LayerKey *left, const LayerKey *right);

static void layer_key_in(LayerKey *k, u32 n64)
{
    u8 b[6];
    nat_bytes_in(b, n64, sizeof b);
    k->head = ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | b[3];
    k->key = (u16)(((u32)b[4] << 8) | b[5]);
}

/* compare(key, element) of the comparator that ROM address `compare` names */
static s32 snd_compare(u32 compare, u32 key, u32 element)
{
    switch (compare) {
    case 0x80016BF8u:
        return pp_snd_macro_id_compare(key, element);
    case 0x80016CE0u:
        return pp_data_sdir_compare((const unk_80042648_t *)nat_ptr(key), (const SampleRecord *)nat_ptr(element));
    case 0x80016E40u:
        return pp_data_entry_compare(key, element);
    case 0x80016F58u: {
        LayerKey left, right;
        layer_key_in(&left, key);
        layer_key_in(&right, element);
        return pp_data_layer_compare(&left, &right);
    }
    case 0x80017018u:
        return pp_data_fx_compare((const unk_800426A0_t *)nat_ptr(key), (const FxDescriptor *)nat_ptr(element));
    }
    return 0;
}

u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare)
{
    s32 low;
    s32 high;
    s32 middle;
    s32 result;
    u32 element;
    if (count != 0) {
        low = 1;
        high = count;
        do {
            middle = (low + high) >> 1;
            element = base + (u32)(size * (middle - 1)) * 1u;
            result = snd_compare(compare, key, element);
            if (result == 0) {
                return element;
            }
            if (result < 0) {
                high = middle - 1;
            } else {
                low = middle + 1;
            }
        } while (high >= low);
    }
    return 0;
}

PPRet pp_thunk_sndBSearch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndBSearch(a[0].v.i, a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_sndBSearch = { "sndBSearch", 0x8001E864u, "iiiii", 'i', 32, pp_thunk_sndBSearch, 'g' };
