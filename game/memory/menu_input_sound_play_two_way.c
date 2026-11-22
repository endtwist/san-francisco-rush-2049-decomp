/*
 * menu_input_sound_play_two_way — plays one of two sounds by a bit mask.
 *
 * Plays sound 46 when bit 1 of arg0 is set, otherwise sound 38, with
 * pp_snd_play(sound, 0, 1, 0).
 *
 * ROM: 0x800FEC60 (60 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_menu_input_sound_play_two_way(s32 arg0);

/* menu_input_sound_play_two_way @ 0x800FEC60 */
void pp_menu_input_sound_play_two_way(s32 arg0)
{
    {
        s32 var_a0;
        if (arg0 & 1)
            {
                var_a0 = 46;
            }
        else
            {
                var_a0 = 38;
            }
        pp_snd_play(var_a0, 0, 1, 0u);
    }
}
