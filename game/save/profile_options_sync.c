/*
 * profile_options_sync — copies the 21 general options between profile and RAM.
 *
 * Takes a profile handle. The first call after boot (flag byte 0x80117428 is 0)
 * sets the flag, loads the 21 general options from the profile into the live array
 * at 0x80146108 with profile_option_get, then calls update_viewport with options
 * 19 and 20 and returns. Every later call writes the live array back into the
 * profile with profile_option_set.
 *
 * Native: the live array is the members of `options` in N64 order (option_cell: the 21 bytes at 0x80146108 .. 0x8014611C are the
 * members value .. screen_y_offset; byte 17 is the global unk_80146119); profile_option_get / profile_option_set stay
 * registry calls with the N64 address of the profile handle.
 *
 * ROM: 0x800B4DA4 (196 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef profile_option_get
s32 pp_profile_option_get(ProfileRef *owner, u8 selector);
#undef update_viewport
void pp_update_viewport(s32 x, s32 y);
#undef profile_option_set
void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);

void pp_profile_options_sync(ProfileRef *handle);

/* option i of the 21 general options (the byte 0x80146108 + i) */
static s8 *option_cell(s32 i)
{
    s8 *const cells[21] = {
        &options.value, &options.radar_on, &options.clock_on, &options.countdown_clock_on, &options.tach_on, &options.speedo_on,
        &options.odometer_on, &options.counters_on, &options.shifter_on, &options.metric, &options.player_arrows, &options.coin_display,
        &options.music_volume, &options.sfx_volume, &options.song, &options.music_mode, &options.language, (s8 *)&unk_80146119,
        &options.wrong_way_on, &options.screen_x_offset, &options.screen_y_offset,
    };

    return cells[i];
}

void pp_profile_options_sync(ProfileRef *handle)
{
    s32 i;

    if (options_80117428.synced == 0) {
        options_80117428.synced = 1;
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

PPRet pp_thunk_profile_options_sync(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_options_sync((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_profile_options_sync = { "profile_options_sync", 0x800B4DA4u, "i", 'v', 32, pp_thunk_profile_options_sync, 'g' };
