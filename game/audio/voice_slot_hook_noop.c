/*
 * voice_slot_hook_noop — empty hook called with a voice slot.
 *
 * The ROM function is just a return. The voice routines call it with a
 * voice's slot while holding the sound lock; nothing happens.
 *
 * ROM: 0x800BF01C (8 bytes)
 */
#include "pp_rt.h"

void pp_voice_slot_hook_noop(void);

void pp_voice_slot_hook_noop(void)
{
    {
    }
}
