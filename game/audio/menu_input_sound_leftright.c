/*
 * menu_input_sound_leftright — plays one of two menu navigation sounds.
 *
 * The argument is a pad button mask. If bit 0x1000 is set sound 41 is played,
 * otherwise sound 44, both through snd_play. The audio options screen calls it
 * on the left/right presses (0x1000 / 0x2000).
 *
 * ROM: 0x800B5F88 (60 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_menu_input_sound_leftright(s32 arg0);

void pp_menu_input_sound_leftright(s32 arg0)
{
    pp_snd_play((arg0 & 4096) ? 41 : 44, 0, 1, 0u);
}

PPRet pp_thunk_menu_input_sound_leftright(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_input_sound_leftright((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_input_sound_leftright = { "menu_input_sound_leftright", 0x800B5F88u, "i", 'v', 32, pp_thunk_menu_input_sound_leftright, 'g' };
