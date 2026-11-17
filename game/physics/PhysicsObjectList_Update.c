/*
 * PhysicsObjectList_Update — runs the callback of every record on the
 * effect-animation list, then updates the audio voices.
 *
 * Walks the list headed at 0x801391F0 (the records linked there by the
 * object-node initialiser); for each record whose callback at +20 is set,
 * calls it with (record, 1). The next pointer is read before the call.
 * Ends with a call to audio_voice_set.
 *
 * ROM: 0x800B0868 (116 bytes)
 */
#include "pp_rt.h"

void pp_PhysicsObjectList_Update(void);


void pp_PhysicsObjectList_Update(void)
{
    {
        u32 temp_v0;
        s32 var_a0;
        s32 var_s0;
        var_a0 = pp_ld_s32(0x801391F0u);
        if (pp_ld_s32(0x801391F0u) != 0)
            {
                var_s0 = pp_ld_s32((u32)pp_ld_s32(0x801391F0u) + 0 * 1u);
            }
        else
            {
                var_s0 = 0;
            }
        if (var_a0 != 0)
            {
                do
                    {
                        temp_v0 = pp_ld_u32((u32)var_a0 + 20 * 1u);
                        if (temp_v0 != 0)
                            {
                                (s32)pp_call_i(temp_v0, "ii", "indirect", 2, pp_ai((u32)var_a0), pp_ai(1));
                            }
                        var_a0 = var_s0;
                        if (var_s0 != 0)
                            {
                                var_s0 = pp_ld_s32((u32)var_a0 + 0 * 1u);
                            }
                    }
                while (var_a0 != 0);
            }
        pp_call_v(0x800B066Cu, "", "audio_voice_set", 0);
    }
}

PPRet pp_thunk_PhysicsObjectList_Update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_PhysicsObjectList_Update();
    return r;
}
const PPPortInfo pp_info_PhysicsObjectList_Update = { "PhysicsObjectList_Update", 0x800B0868u, "", 'v', 32, pp_thunk_PhysicsObjectList_Update, 'g' };
