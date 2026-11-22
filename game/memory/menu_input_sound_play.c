/*
 * menu_input_sound_play — plays a sound chosen by a bit mask.
 *
 * Picks sound 46 when bit 1 of arg0 is set, else 37 when bit 2 is set, else 38,
 * and plays it with pp_snd_play(sound, 0, 1, 0). Menu code passes the pad word.
 *
 * ROM: 0x800B5FC4 (80 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_menu_input_sound_play(s32 arg0);

/* menu_input_sound_play @ 0x800B5FC4 */
void pp_menu_input_sound_play(s32 arg0)
{
    {
        s32 type;
        type = (arg0 & 1) ? 46 : ((arg0 & 2) ? 37 : 38);
        pp_snd_play(type, 0, 1, 0u);
    }
}

PPRet pp_thunk_menu_input_sound_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_input_sound_play((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_input_sound_play = { "menu_input_sound_play", 0x800B5FC4u, "i", 'v', 32, pp_thunk_menu_input_sound_play, 'g' };
