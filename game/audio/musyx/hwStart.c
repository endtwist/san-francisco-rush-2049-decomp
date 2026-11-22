/*
 * hwStart — MusyX hardware layer: starts voice `index` (hw_voice_activate).
 *
 * ROM: 0x800149BC (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hw_voice_activate(u16 index);

void pp_hwStart(u32 index);

void pp_hwStart(u32 index)
{
    pp_hw_voice_activate((u16)index);
}
