/*
 * world_trigger_check — resets the text drawing style.
 *
 * Under the display lock (0x801461D0) it loads the default text style
 * (text_style_defaults on 0x80149B48 and neighbours), selects the font held in
 * the byte at 0x80149DA0, sets the flag word 0x80149B88 to 0 (0x8000 when the
 * word at 0x8002AFC4 is at least 221) and clears the bytes 0x8011474C and
 * 0x8011473C.
 *
 * ROM: 0x800EDCE8 (216 bytes)
 */
#include "pp_rt.h"

void pp_world_trigger_check(void);

/* world_trigger_check @ 0x800EDCE8 */
void pp_world_trigger_check(void)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        pp_call_v(0x800B6748u, "iiiiiii", "text_style_defaults", 7, pp_ai(0x80149B48u), pp_ai(0x80114748u), pp_ai(0x80149D92u), pp_ai(0x80149D9Eu), pp_ai(0x80149DA0u), pp_ai(0x80149B60u), pp_ai(0x80149B70u));
        (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)(s32)pp_ld_s8(0x80149DA0u)));
        pp_st_s32(0x80149B88u, 0);
        if (pp_ld_s32(0x8002AFC4u) >= 221)
            {
                pp_st_s32(0x80149B88u, 32768);
            }
        pp_st_s8(0x8011474Cu, 0);
        pp_st_s8(0x8011473Cu, 0);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_world_trigger_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_trigger_check();
    return r;
}
const PPPortInfo pp_info_world_trigger_check = { "world_trigger_check", 0x800EDCE8u, "", 'v', 32, pp_thunk_world_trigger_check, 'g' };
