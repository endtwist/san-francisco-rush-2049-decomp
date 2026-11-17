/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : in_stick_dpad_get
 *   ROM addr : 0x800DDEA4   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DDEA4.c (byte-matched; lock src/blob/func_800DDEA4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/input/in_stick_dpad_get.c (see docs/058). */
#include "pp_rt.h"

s8 pp_in_stick_dpad_get(s32 arg0);

/* in_stick_dpad_get @ 0x800DDEA4: mechanically ported by port.py */
s8 pp_in_stick_dpad_get(s32 arg0)
{
    {
        if (arg0 == -1)
            {
                if (pp_ld_s8(0x80149B74u) == 0)
                    {
                        return 0;
                    }
                if (pp_ld_s8(0x80149B75u) == 0)
                    {
                        return 0;
                    }
                if (pp_ld_s8(0x80149B76u) == 0)
                    {
                        return 0;
                    }
                if (pp_ld_s8(0x80149B77u) == 0)
                    {
                        return 0;
                    }
                return 1;
            }
        return pp_ld_s8((u32)arg0 + 2148859904u + (u32)-25740 * 1u);
    }
}

PPRet pp_thunk_in_stick_dpad_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_in_stick_dpad_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_in_stick_dpad_get = { "in_stick_dpad_get", 0x800DDEA4u, "i", 'i', 8, pp_thunk_in_stick_dpad_get, 'g' };
