/*
 * hwIsActive — MusyX hardware layer: returns whether voice `index` is
 * active.
 *
 * ROM: 0x8001467C (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

u8 pp_hwIsActive(s32 index);

u8 pp_hwIsActive(s32 index)
{
    return (u8)(MX_VOICE(index)->active != 0);
}
