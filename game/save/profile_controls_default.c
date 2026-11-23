/*
 * profile_controls_default — writes the default 10-entry control config.
 *
 * Stores the ten button codes 1, 2, 19, 9, 15, 16, 14, 8, 13, 7 through `controls`; the profile initialiser points it at the
 * profile's control-config area.
 *
 * ROM: 0x800C77C4 (84 bytes)
 */
#include "native/nat_buf.h"

void pp_profile_controls_default(s8 *controls);

void pp_profile_controls_default(s8 *controls)
{
    static const s8 defaults[10] = { 1, 2, 19, 9, 15, 16, 14, 8, 13, 7 };
    s32 i;

    for (i = 0; i != 10; i++) {
        controls[i] = defaults[i];
    }
}
