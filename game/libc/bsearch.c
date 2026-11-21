/*
 * bsearch — C library binary search (bsearch).
 *
 * Searches `n` elements of `size` bytes starting at `base` for `key`, calling the
 * comparison function `compar(key, element)` and returning the matching element's address or 0.
 * Returns 0 at once when n or size is 0. After the halving loop it makes one last comparison
 * against the single remaining candidate.
 *
 * Native: the comparison function is one of the three the callers pass (the texture and palette name search of the resource banks, the venue header
 * search of the race load, the model name search of the front end: nat_dispatch.h style static target set, the ROM address selects the native
 * comparator). The key and the elements are texts in loader data outside the native model, so the comparators take their N64 addresses, as the
 * registry calls them. An address outside the set is a fault. Under the harness the comparison is the registry call of the original.
 *
 * ROM: 0x80092C58 (296 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"

typedef s32 (*BsearchCompare)(u32 key, u32 element);

u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar);

extern s32 pp_validate_and_call(const char *a, const char *b);   /* audio/validate_and_call.c (0x80095120) */
extern s32 race_load_cmp_name(u32 a, u32 b);                      /* race/race_load.c (0x8009508C) */
extern s32 race_load_cmp_name4(u32 a, u32 b);                     /* race/race_load.c (0x8008AD48) */

/* 0x80095120: the name compare of at most 15 characters, from the addresses of the two texts */
static s32 compare_names_15(u32 key, u32 element)
{
    return pp_validate_and_call(key != 0 ? (const char *)nat_ptr(key) : NULL, element != 0 ? (const char *)nat_ptr(element) : NULL);
}

typedef struct {
    u32 rom;
    BsearchCompare compare;
} BsearchTarget;

static const BsearchTarget bsearch_targets[] = {
    { 0x80095120u, compare_names_15 },
    { 0x8009508Cu, race_load_cmp_name },
    { 0x8008AD48u, race_load_cmp_name4 }
};

static BsearchCompare comparator(u32 rom)
{
    u32 i;

    for (i = 0; i < sizeof bsearch_targets / sizeof bsearch_targets[0]; i++) {
        if (bsearch_targets[i].rom == rom)
            return bsearch_targets[i].compare;
    }
    pp_fault("bsearch: comparison function outside the known set", rom);
    return NULL;
}

/* entity_name_copy @ 0x80092C58 */
u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar)
{
    s32 adjust;
    u32 end;
    u32 mid;
    s32 result;

    if (n == 0 || size == 0)
        return 0;
    end = base + n * size * 1u;
    while (n != 0) {
        mid = base + pp_div_u32(n, 2) * size * 1u;
        NAT_CALL(result = (s32)pp_call_i(compar, "ii", "indirect", 2, pp_ai(key), pp_ai(mid)), result = comparator(compar)(key, mid));
        if (result < 0) {
            n = pp_div_u32(n, 2);
        } else if (result > 0) {
            base = mid + size * 1u;
            adjust = (n & 1) ? 0 : 1;
            n = pp_div_u32(n, 2) - (u32)adjust;
        } else {
            return mid;
        }
    }
    if (base < end) {
        NAT_CALL(result = (s32)pp_call_i(compar, "ii", "indirect", 2, pp_ai(key), pp_ai(base)), result = comparator(compar)(key, base));
        if (result == 0)
            return base;
    }
    return 0;
}

PPRet pp_thunk_bsearch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_bsearch(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_bsearch = { "bsearch", 0x80092C58u, "iiiii", 'i', 32, pp_thunk_bsearch, 'g' };
