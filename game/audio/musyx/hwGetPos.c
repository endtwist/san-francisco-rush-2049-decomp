/*
 * hwGetPos — MusyX hardware layer: returns the latched play position (voice
 * record offset 20) of voice `index`.
 *
 * ROM: 0x80014C18 (40 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

u32 pp_hwGetPos(s32 index);

u32 pp_hwGetPos(s32 index)
{
    return MX_VOICE(index)->position14;
}
