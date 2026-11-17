/*
 * music_start_selected — sets the music volume and starts the song chosen in
 * the options.
 *
 * Does nothing when the music volume option (byte 0x80146108 + 12) is 0. The
 * song is the entry of the per-track table at 0x8010FFD4 for track_index, or,
 * when that is -1, a random number 0..11 other than 5 from the game's LCG at
 * 0x8011735C. The volume is posted with snd_master_volume_queue as option / 10, with a fade
 * of 1.0 when mode is nonzero and the float at 0x801241A8 otherwise. Then the
 * song option (byte 0x80146108 + 14) decides: 12 starts the selected song, a
 * value below 12 starts that song, anything above starts nothing. Songs are
 * started by posting the start-music sound command with sync_entry_register.
 *
 * ROM: 0x800D6160 (304 bytes)
 */
#include "pp_rt.h"

void pp_music_start_selected(s32 mode);

void pp_music_start_selected(s32 mode)
{
    {
        s32 selected;
        s8 level;
        u32 seed;
        f32 amount;
        level = pp_ld_s8(0x80146108u + 12 * 1u);
        if (level)
            {
                selected = pp_ld_s32(0x8010FFD4u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
                if (selected == -1)
                    {
                        do
                            {
                                seed = (u32)pp_ld_s32(0x8011735Cu) * 1103515245 + 12345;
                                pp_st_s32(0x8011735Cu, (s32)seed);
                                selected = pp_f2i_s32(((f32)(((s32)seed >> 16) & 32767) * 12.0f) / 32768.0f);
                            }
                        while (selected == 5);
                    }
                if (mode)
                    amount = 1.0f;
                else
                    amount = pp_ld_f32(0x801241A8u);
                pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)level / 1.0e1f), pp_af(amount), pp_ai(1), pp_ai(0));
                if (pp_ld_s8(0x80146108u + 14 * 1u) == 12)
                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)selected), pp_ai(1));
                else
                    if (pp_ld_s8(0x80146108u + 14 * 1u) < 12)
                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(s32)pp_ld_s8(0x80146108u + 14 * 1u)), pp_ai(1));
            }
    }
}

PPRet pp_thunk_music_start_selected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_start_selected((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_music_start_selected = { "music_start_selected", 0x800D6160u, "i", 'v', 32, pp_thunk_music_start_selected, 'g' };
