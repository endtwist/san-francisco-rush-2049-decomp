/*
 * profile_colour_get — returns the car colour of the current mode block.
 *
 * Takes a profile handle. The mode byte at +71 picks the block: the colour byte
 * is +98 for mode 6, +114 for mode 4, +134 for mode 5 and +78 for any other
 * mode.
 *
 * ROM: 0x800CDDE8 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"

u8 pp_profile_colour_get(const ProfileOwner *owner);

u8 pp_profile_colour_get(const ProfileOwner *owner)
{
    const NlProfile *p = owner->object->resource->fields;       /* slot +0, object +44, handle +0 */

    switch (p->head.mode) {                                      /* N64 +71 */
    case 6:
        return p->m_battle.colour;                               /* +98 */
    case 4:
        return p->m_stunt.colour;                                /* +114 */
    case 5:
        return p->m_other.colour;                                /* +134 */
    default:
        return p->m_race.colour;                                 /* +78 */
    }
}
