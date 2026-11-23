/*
 * profile_track_option_get — reads one per-track option from the race group's option table.
 *
 * Arguments are a profile handle, an option selector and a mode (unused). The selectors 21-24 and 26-31 read the ten signed option
 * bytes of the table in order; any other selector gives 0. Never called in the 22 recorded sessions (profile_option_get does the
 * same lookup for the game); it has targeted test cases of its own.
 *
 * ROM: 0x800B4B00 (148 bytes)
 */
#include "native/types.h"

s8 profile_track_option_get(const ProfileRef *handle, u8 selector, s32 mode);

s8 profile_track_option_get(const ProfileRef *handle, u8 selector, s32 mode)
{
    const ProfileBlock *p = handle->slot->next->data;
    s32 option;

    (void)mode;
    switch ((s32)selector) {
    case 21: case 22: case 23: case 24:
        option = selector - 21;
        break;
    case 26: case 27: case 28: case 29: case 30: case 31:
        option = selector - 22;
        break;
    default:
        return 0;
    }
    return (s8)p->a[4 + option];
}
