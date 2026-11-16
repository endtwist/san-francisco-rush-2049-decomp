/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_call_minimal
 *   ROM addr : 0x80090254   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_call_minimal.c (byte-matched; lock src/blob/sound_call_minimal.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_call_minimal.c (see docs/058). */
#include "pp_rt.h"

void pp_sound_call_minimal(s16 arg0);

/* sound_call_minimal @ 0x80090254: mechanically ported by port.py */
void pp_sound_call_minimal(s16 arg0)
{
    {
        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(arg0)), pp_ai((u32)(0)), pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_sound_call_minimal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_call_minimal((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_call_minimal = { "sound_call_minimal", 0x80090254u, "i", 'v', 32, pp_thunk_sound_call_minimal, 'g' };
