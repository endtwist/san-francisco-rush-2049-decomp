/*
 * hw_voice_hold_clear — MusyX hardware layer: clears a voice's key-held flag
 * (offset 1), so the next envelope update releases it.
 *
 * ROM: 0x800149DC (40 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hw_voice_hold_clear(s32 index);

void pp_hw_voice_hold_clear(s32 index)
{
    MX_VOICE(index)->held = 0;
}
