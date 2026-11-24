/*
 * sndFXCheck — MusyX API: returns the voice id if it still refers to a live
 * voice (pp_vidGetInternalId() finds it), else 0xFFFFFFFF.
 *
 * ROM: 0x800201D0 (48 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u32 pp_sndFXCheck(u32 value)
{
    if (pp_vidGetInternalId(value) != -1) {
        return value;
    }
    return 0xFFFFFFFFu;
}
