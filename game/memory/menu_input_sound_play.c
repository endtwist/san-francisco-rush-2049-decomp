/*
 * menu_input_sound_play — plays a sound chosen by a bit mask.
 *
 * Picks sound 46 when bit 0 of pad is set, else 37 when bit 1 is set, else 38,
 * and plays it with pp_snd_play(sound, 0, 1, 0). Menu code passes the pad word.
 *
 * ROM: 0x800B5FC4 (80 bytes)
 */
#include "native/types.h"

u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_menu_input_sound_play(s32 pad);

void pp_menu_input_sound_play(s32 pad)
{
    s32 type = (pad & 1) ? 46 : ((pad & 2) ? 37 : 38);

    pp_snd_play(type, 0, 1, 0u);
}
