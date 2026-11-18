/*
 * hwKeyOff — MusyX hardware layer: key-off for a voice.
 *
 * For an active voice sets the release time to 20. If the voice's key-held
 * flag (offset 1) is set it is cleared and the next envelope update releases
 * the voice; if it is already clear the envelope goes into its release phase
 * at once.
 *
 * ROM: 0x80014B3C (116 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hwKeyOff(s32 index);

void pp_hwKeyOff(s32 index)
{
    {
        if (pp_ld_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 0 /*AudioState.active*/) != 0)
            {
                pp_st_u16(LD(g_hw.voice_slots) + (u32)index * 104u + 40 /*AudioState.release_count*/, 20);
                if (pp_ld_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 1 /*AudioState.pending*/) != 0)
                    {
                        pp_st_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 1 /*AudioState.pending*/, 0);
                    }
                else
                    {
                        hw_env_release(pp_ld_u32(0x80038294u) + (u32)index * 104u);
                    }
            }
    }
}

PPRet pp_thunk_hwKeyOff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwKeyOff((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwKeyOff = { "hwKeyOff", 0x80014B3Cu, "i", 'v', 32, pp_thunk_hwKeyOff, 'g' };
