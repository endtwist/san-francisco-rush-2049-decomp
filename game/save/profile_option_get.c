/*
 * profile_option_get — reads one option value from a profile.
 *
 * Arguments are a profile handle and an option selector. Selectors below 21 are
 * general options, read from profile data +32 + selector. Selectors 21 and up are
 * per-track options, whose location depends on the track index at 0x8014978C:
 * indexes 0-5 and 19-24 read the 10-byte table at +80 (selectors 21-31, with
 * gaps), 6-13 the table at +100 (selectors 23, 28-30, 37-40), 14-17 the table at
 * +116 (selectors 23, 28-30, 32-36) and anything else the table at +136
 * (selectors 23, 28-30). An unknown selector gives 0.
 * The four table readers are private helpers, one per table.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (link +44) -> ProfileSlot (data) -> ProfileBlock (the note image, native/nat_profile_blk.h);
 * the four tables are one selector-to-byte map each (option_table_index), the byte is read through pb_at. A handle without a data link is a
 * fault (the original read through address 0).
 *
 * ROM: 0x800B4B94 (528 bytes)
 * ROM: 0x800B4B00 (148 bytes)  profile_track_option_get
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_profile_blk.h"

s32 pp_profile_option_get(ProfileRef *owner, u8 selector);

/* the byte (0-based) of the table that `selector` names, -1 for a selector the table has no byte for; table 0: +80, 1: +100, 2: +116, 3: +136 */
static s32 option_table_index(s32 table, u8 selector)
{
    switch (selector) {
    case 21: return table == 0 ? 0 : -1;
    case 22: return table == 0 ? 1 : -1;
    case 23: return 0 + (table == 0 ? 2 : 0);
    case 24: return table == 0 ? 3 : -1;
    case 26: return table == 0 ? 4 : -1;
    case 27: return table == 0 ? 5 : -1;
    case 28: return table == 0 ? 6 : 1;
    case 29: return table == 0 ? 7 : 2;
    case 30: return table == 0 ? 8 : 3;
    case 31: return table == 0 ? 9 : -1;
    case 32: return table == 2 ? 4 : -1;
    case 33: return table == 2 ? 5 : -1;
    case 34: return table == 2 ? 6 : -1;
    case 35: return table == 2 ? 7 : -1;
    case 36: return table == 2 ? 8 : -1;
    case 37: return table == 1 ? 4 : -1;
    case 38: return table == 1 ? 5 : -1;
    case 39: return table == 1 ? 6 : -1;
    case 40: return table == 1 ? 7 : -1;
    default: return -1;
    }
}

s32 pp_profile_option_get(ProfileRef *owner, u8 selector)
{
    ProfileBlock *data = pb_data(owner->slot);
    s32 mode;
    s32 table;
    s32 index;
    static const u32 base[4] = { 80, 100, 116, 136 };

    if (selector < 21) {
        return (s8)*pb_at(data, 32u + selector, 1);
    }
    mode = track_index;
    if ((mode >= 0 && mode < 6) || (mode >= 19 && mode < 25)) {
        table = 0;
    } else if (mode >= 6 && mode < 14) {
        table = 1;
    } else if (mode >= 14 && mode < 18) {
        table = 2;
    } else {
        table = 3;
    }
    index = option_table_index(table, selector);
    if (index < 0) {
        return 0;
    }
    return (s8)*pb_at(data, base[table] + (u32)index, 1);
}

PPRet pp_thunk_profile_option_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_profile_option_get((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_option_get = { "profile_option_get", 0x800B4B94u, "ii", 'i', 32, pp_thunk_profile_option_get, 'g' };
