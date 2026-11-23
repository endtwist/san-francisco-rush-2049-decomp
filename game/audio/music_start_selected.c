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
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_sync_entry_register(s32 arg0, s32 arg1);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_music_start_selected(s32 mode);

void pp_music_start_selected(s32 mode)
{
    s32 selected;
    s8 level = options.music_volume;
    f32 amount;

    if (level == 0)
        return;
    selected = track_song_table[nat_idx(track_index, 19)];
    if (selected == -1) {
        do {
            u32 next = (u32)seed.state * 1103515245u + 12345u;

            seed.state = (s32)next;
            selected = pp_f2i_s32(((f32)(((s32)next >> 16) & 32767) * 12.0f) / 32768.0f);
        } while (selected == 5);
    }
    amount = mode ? 1.0f : music_start_amount;
    pp_snd_master_volume_queue((f32)level / 1.0e1f, amount, 1, 0);
    if (options.song == 12)
        pp_sync_entry_register(selected, 1);
    else if (options.song < 12)
        pp_sync_entry_register((s32)options.song, 1);
}

PPRet pp_thunk_music_start_selected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_start_selected((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_music_start_selected = { "music_start_selected", 0x800D6160u, "i", 'v', 32, pp_thunk_music_start_selected, 'g' };
