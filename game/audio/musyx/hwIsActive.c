/*
 * hwIsActive — MusyX hardware layer: returns whether voice `index` is
 * active.
 *
 * ROM: 0x8001467C (48 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


u8 hwIsActive(s32 index)
{
    return (u8)(MX_VOICE(index)->active != 0);
}
