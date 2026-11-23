/*
 * profile_options_sync — copies the 21 general options between profile and RAM.
 *
 * Takes a profile handle. The first call after boot (options_sync.synced is 0) sets the flag, loads the 21 general options from the
 * profile into the live options with profile_option_get, then calls update_viewport with the screen offsets and returns. Every later
 * call writes the live options back into the profile with profile_option_set.
 *
 * ROM: 0x800B4DA4 (196 bytes)
 */
#include "native/types.h"
#include "save/profile_options.h"
s32 pp_profile_option_get(ProfileRef *owner, u8 selector);
void pp_update_viewport(s32 x, s32 y);
void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);

void pp_profile_options_sync(ProfileRef *handle);

void pp_profile_options_sync(ProfileRef *handle)
{
    s32 i;

    if (options_sync.synced == 0) {
        options_sync.synced = 1;
        for (i = 0; i < 21; i++) {
            *option_cell(i) = (s8)pp_profile_option_get(handle, (u8)(i & 255));
        }
        pp_update_viewport(options.screen_x_offset, options.screen_y_offset);
        return;
    }
    for (i = 0; i < 21; i++) {
        pp_profile_option_set(handle, (u8)(i & 255), (s8)*option_cell(i));
    }
}
