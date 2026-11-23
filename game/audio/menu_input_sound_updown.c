/*
 * menu_input_sound_updown — plays one of two menu navigation sounds.
 *
 * The argument is a pad button mask. If the up button (0x400) is set sound 40 is played, otherwise sound 39, both through snd_play. The audio
 * options screen calls it on the up/down presses.
 *
 * ROM: 0x800B5F4C (60 bytes)
 */
#include "native/types.h"
#include "rom_calls.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_menu_input_sound_updown(s32 arg0)
{
    pp_snd_play((arg0 & 1024) ? 40 : 39, 0, 1, 0u);
}
