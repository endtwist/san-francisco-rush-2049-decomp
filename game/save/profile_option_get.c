/*
 * profile_option_get — reads one option value from a profile.
 *
 * Arguments are a profile handle and an option selector. Selectors below 21 are general options. Selectors 21 and up are per-track
 * options, whose table depends on the track index (option_table_of_track): tracks 0-5 and 19-24 read the first table (selectors
 * 21-31, with gaps), 6-13 the second (selectors 23, 28-30, 37-40), 14-17 the third (selectors 23, 28-30, 32-36) and anything else
 * the fourth (selectors 23, 28-30). An unknown selector gives 0. A handle without a data link is a fault.
 *
 * ROM: 0x800B4B94 (528 bytes)
 * ROM: 0x800B4B00 (148 bytes)  profile_track_option_get
 */
#include "native/nat_profile_blk.h"
#include "save/profile_options.h"

s32 pp_profile_option_get(ProfileRef *owner, u8 selector);

s32 pp_profile_option_get(ProfileRef *owner, u8 selector)
{
    ProfileBlock *data = pb_data(owner->slot);
    s32 table;
    s32 index;
    static const u32 base[4] = { 80, 100, 116, 136 };

    if (selector < 21) {
        return (s8)*pb_at(data, 32u + selector, 1);
    }
    table = option_table_of_track(track_index);
    index = option_table_index(table, selector);
    if (index < 0) {
        return 0;
    }
    return (s8)*pb_at(data, base[table] + (u32)index, 1);
}
