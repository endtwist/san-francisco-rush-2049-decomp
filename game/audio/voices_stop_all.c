/*
 * voices_stop_all — flags every active voice for stopping.
 *
 * For each of the 0x801460F4 entries of the voice table (*0x80144C48,
 * 24 bytes each) whose byte +0 is non-zero, sets the stop-request byte
 * at +4 to 1. Then sets the stop-pending byte 0x8011028C, which the audio
 * thread clears once it has carried out the stops.
 *
 * ROM: 0x800958B8 (100 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_voices_stop_all(void);

/* Flags every active voice slot (rec57) to stop and raises the stop-pending flag. The flag is the byte at N64 +0 of the word
 * snd_voices_80110288.stop_pending (big-endian: its top byte). */
void pp_voices_stop_all(void)
{
    s32 i;
    for (i = 0; i < snd_voices_801460F4.count && i < (s32)(sizeof rec57 / sizeof rec57[0]); i++) {
        if (rec57[i].unk_0)
            rec57[i].unk_4 = 1;
    }
    snd_voices_80110288.stop_pending = (s32)(((u32)snd_voices_80110288.stop_pending & 0x00FFFFFFu) | (1u << 24));
}

PPRet pp_thunk_voices_stop_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_stop_all();
    return r;
}
const PPPortInfo pp_info_voices_stop_all = { "voices_stop_all", 0x800958B8u, "", 'v', 32, pp_thunk_voices_stop_all, 'g' };
