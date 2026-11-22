/*
 * profile_track_option_get — reads one per-track option from the +80 table.
 *
 * Arguments are a profile handle, an option selector and a mode (unused). The
 * selectors 21-24 and 26-31 read the signed bytes at profile data +80 through +89
 * in order; any other selector gives 0.
 *
 * ROM: 0x800B4B00 (148 bytes)
 *
 * Native: the handle chain is the ProfileOwner / ProfileObject / ProfileResource of native/profile_types.h and ends in the loader's typed
 * profile (NlProfile): the ten bytes at +80 are m_race.opts[0..9]. The option bytes are read as signed bytes, as the original loaded them.
 * Never called in the 22 sessions (profile_option_get.c has its own static copy that the game runs): the cases are targeted seeds
 * (tools/native/targeted/r2_b7_profile_track_option_get.py).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"

s8 profile_track_option_get(const ProfileOwner *owner, u8 selector, s32 mode);

s8 profile_track_option_get(const ProfileOwner *owner, u8 selector, s32 mode)
{
    const NlProfile *p = owner->object->resource->fields;       /* slot +0, object +44, handle +0 */

    (void)mode;
    switch ((s32)selector) {
    case 21:
        return (s8)p->m_race.opts[0];
    case 22:
        return (s8)p->m_race.opts[1];
    case 23:
        return (s8)p->m_race.opts[2];
    case 24:
        return (s8)p->m_race.opts[3];
    case 26:
        return (s8)p->m_race.opts[4];
    case 27:
        return (s8)p->m_race.opts[5];
    case 28:
        return (s8)p->m_race.opts[6];
    case 29:
        return (s8)p->m_race.opts[7];
    case 30:
        return (s8)p->m_race.opts[8];
    case 31:
        return (s8)p->m_race.opts[9];
    default:
        return 0;
    }
}
