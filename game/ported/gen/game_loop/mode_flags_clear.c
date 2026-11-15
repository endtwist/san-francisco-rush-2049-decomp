/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mode_flags_clear
 *   ROM addr : 0x800BAF64   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/mode_flags_clear.c (byte-matched; lock src/blob/mode_flags_clear.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/mode_flags_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_mode_flags_clear(void);

/* mode_flags_clear @ 0x800BAF64: mechanically ported by port.py */
void pp_mode_flags_clear(void)
{
    {
        pp_st_u8((0x80110680u + 0 /*.first*/), ((u8)(0)));
        pp_st_u8((0x80110680u + 1 /*.second*/), ((u8)(0)));
        pp_call_v(0x800BADE0u, "", "audio_dsp_process", 0);
    }
}

PPRet pp_thunk_mode_flags_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mode_flags_clear();
    return r;
}
const PPPortInfo pp_info_mode_flags_clear = { "mode_flags_clear", 0x800BAF64u, "", 'v', 32, pp_thunk_mode_flags_clear, 'g' };
