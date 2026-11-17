/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : ambient_sounds_clear
 *   ROM addr : 0x800B557C   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/ambient_sounds_clear.c (byte-matched; lock src/blob/ambient_sounds_clear.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/ambient_sounds_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_ambient_sounds_clear(void);

/* ambient_sounds_clear @ 0x800B557C: mechanically ported by port.py */
void pp_ambient_sounds_clear(void)
{
    {
        u32 var_s0;
        s32 temp_a0;
        if (pp_ld_s32(0x80114624u) != 0)
            {
                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x80114624u)));
                pp_st_s32(0x80114624u, 0);
            }
        do
            {
                var_s0 = 0x80114628u;
                do
                    {
                        temp_a0 = pp_ld_s32(var_s0);
                        if (temp_a0 != 0)
                            {
                                pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai((u32)temp_a0));
                                pp_st_s32(var_s0, 0);
                            }
                        var_s0 += 1 * 4u;
                    }
                while (var_s0 != 0x80114638u);
            }
        while (0);
    }
}

PPRet pp_thunk_ambient_sounds_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ambient_sounds_clear();
    return r;
}
const PPPortInfo pp_info_ambient_sounds_clear = { "ambient_sounds_clear", 0x800B557Cu, "", 'v', 32, pp_thunk_ambient_sounds_clear, 'g' };
