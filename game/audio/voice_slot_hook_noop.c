/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : voice_slot_hook_noop
 *   ROM addr : 0x800BF01C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BF01C.c (byte-matched; lock src/blob/func_800BF01C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voice_slot_hook_noop.c (see docs/058). */
#include "pp_rt.h"

void pp_voice_slot_hook_noop(void);

/* voice_slot_hook_noop @ 0x800BF01C: mechanically ported by port.py */
void pp_voice_slot_hook_noop(void)
{
    {
    }
}

PPRet pp_thunk_voice_slot_hook_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_slot_hook_noop();
    return r;
}
const PPPortInfo pp_info_voice_slot_hook_noop = { "voice_slot_hook_noop", 0x800BF01Cu, "", 'v', 32, pp_thunk_voice_slot_hook_noop, 'g' };
