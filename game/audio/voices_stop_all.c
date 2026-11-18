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
#include "state.h"

void pp_voices_stop_all(void);

void pp_voices_stop_all(void)
{
    {
        s32 i;
        for (i = 0; i < LD(snd_voices.count); i++)
            {
                if (pp_ld_s8(LD(snd_voices.table) + (u32)i * 24u + 0 /*.active*/))
                    {
                        pp_st_u8(LD(snd_voices.table) + (u32)i * 24u + 4 /*.flag*/, 1);
                    }
            }
        pp_st_u8(0x8011028Cu, 1);
    }
}

PPRet pp_thunk_voices_stop_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_stop_all();
    return r;
}
const PPPortInfo pp_info_voices_stop_all = { "voices_stop_all", 0x800958B8u, "", 'v', 32, pp_thunk_voices_stop_all, 'g' };
