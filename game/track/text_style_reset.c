/*
 * text_style_reset — resets the text drawing style.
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
#include "state.h"
#include "rom_calls.h"

void pp_text_style_reset(void);

/* text_style_reset @ 0x800EDCE8 */
void pp_text_style_reset(void)
{
    {
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_style_defaults(0x80149B48u, 0x80114748u, 0x80149D92u, 0x80149D9Eu, 0x80149DA0u, 0x80149B60u, 0x80149B70u);
        text_font_set((s32)pp_ld_s8(0x80149DA0u));
        pp_st_s32(0x80149B88u, 0);
        if (LD(g_video.height) >= 221)
            {
                pp_st_s32(0x80149B88u, 32768);
            }
        pp_st_s8(0x8011474Cu, 0);
        pp_st_s8(0x8011473Cu, 0);
        rom_osSendMesg(0x801461D0u, 0, 0);
    }
}

PPRet pp_thunk_text_style_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_style_reset();
    return r;
}
const PPPortInfo pp_info_text_style_reset = { "text_style_reset", 0x800EDCE8u, "", 'v', 32, pp_thunk_text_style_reset, 'g' };
