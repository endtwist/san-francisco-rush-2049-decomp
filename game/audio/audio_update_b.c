/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_update_b
 *   ROM addr : 0x800F73FC   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_update_b.c (byte-matched; lock src/blob/audio_update_b.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_update_b.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_update_b(s32 arg0, s32 arg1);

/* audio_update_b @ 0x800F73FC: mechanically ported by port.py */
void pp_audio_update_b(s32 arg0, s32 arg1)
{
    {
        if ((arg0 != 0))
            {
                pp_call_v(0x800F733Cu, "", "UpdateActiveObjects", 0);
            }
        if ((arg1 != 0))
            {
                ((s32)pp_call_i(0x800B0868u, "", "PhysicsObjectList_Update", 0));
            }
        pp_call_v(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
        pp_call_v(0x800A04C4u, "i", "Input_ProcessGameplayPad", 1, pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_audio_update_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_update_b((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_audio_update_b = { "audio_update_b", 0x800F73FCu, "ii", 'v', 32, pp_thunk_audio_update_b, 'g' };
