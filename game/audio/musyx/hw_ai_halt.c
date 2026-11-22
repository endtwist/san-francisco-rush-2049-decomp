/*
 * hw_ai_halt — MusyX hardware layer: sets the AI pause flag (hw.ai_paused) so
 * the AI thread ignores further events.
 *
 * ROM: 0x80014D1C (20 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_hw_ai_halt(void);

void pp_hw_ai_halt(void)
{
    hw.ai_paused = 1;
}
