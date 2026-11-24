/*
 * hwStart — MusyX hardware layer: starts voice `index` (hw_voice_activate).
 *
 * ROM: 0x800149BC (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_hwStart(u32 index)
{
    pp_hw_voice_activate((u16)index);
}
