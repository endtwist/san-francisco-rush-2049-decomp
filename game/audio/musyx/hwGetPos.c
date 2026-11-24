/*
 * hwGetPos — MusyX hardware layer: returns the latched play position
 * (AudioState.position14) of voice `index`.
 *
 * ROM: 0x80014C18 (40 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


u32 pp_hwGetPos(s32 index)
{
    return MX_VOICE(index)->position14;
}
