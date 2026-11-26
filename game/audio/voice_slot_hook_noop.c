/*
 * voice_slot_hook_noop — empty hook called with a voice slot.
 *
 * In the original, voice_release, voice_is_playing and voice_position_set call it with the voice's slot word while holding the sound lock;
 * nothing happens. The converted callers leave the call out: it has no effect, and loading the slot word has none either.
 *
 * ROM: 0x800BF01C (8 bytes)
 */

void pp_voice_slot_hook_noop(void)
{
}
