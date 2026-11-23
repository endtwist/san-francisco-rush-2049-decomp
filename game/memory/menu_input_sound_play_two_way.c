/*
 * menu_input_sound_play_two_way — plays one of two sounds by a bit mask.
 *
 * Plays sound 46 when bit 0 of arg0 is set, otherwise sound 38, with
 * pp_snd_play(sound, 0, 1, 0).
 *
 * ROM: 0x800FEC60 (60 bytes)
 */
#include "native/types.h"

u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_menu_input_sound_play_two_way(s32 arg0);

void pp_menu_input_sound_play_two_way(s32 arg0)
{
    pp_snd_play((arg0 & 1) ? 46 : 38, 0, 1, 0u);
}
