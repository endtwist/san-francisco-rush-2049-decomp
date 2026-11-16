/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : display_enable   ROM addr : 0x800C8FA4   size: 316 bytes
 *   source   : cloud/work/frontier/w3c/display_enable/best.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/display_enable.c. */
#include "pp_rt.h"

void pp_display_enable(s32 on);

/* display_enable @ 0x800C8FA4: mechanically ported by port.py */
void pp_display_enable(s32 on)
{
    {
        if (on)
            {
                if ((pp_ld_s32(0x801174C0u) == 0))
                    {
                        if (pp_ld_s8(0x8011ED04u))
                            {
                                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                                pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(((u32)(0x8038A400u)))), pp_ai((u32)(0)));
                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                                pp_st_s8(0x8011ED04u, ((s8)(0)));
                            }
                        pp_call_v(0x800A133Cu, "", "sync_maxpath_to_checkpoint", 0);
                        pp_st_s32(0x801174C0u, 1);
                    }
            }
        else
            if (pp_ld_s32(0x801174C0u))
                {
                    if (pp_ld_s8(0x8011ED00u))
                        {
                            ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
                            pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(((u32)(0x8038A400u)))), pp_ai((u32)(0)));
                            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
                            pp_st_s8(0x8011ED00u, ((s8)(0)));
                        }
                    pp_st_s32(0x801174C0u, 0);
                }
    }
}

PPRet pp_thunk_display_enable(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_display_enable((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_display_enable = { "display_enable", 0x800C8FA4u, "i", 'v', 32, pp_thunk_display_enable, 'g' };
