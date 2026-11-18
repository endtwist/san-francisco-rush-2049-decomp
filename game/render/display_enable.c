/*
 * display_enable — turns the 3D display state on or off.
 *
 * With on set and 0x801174C0 clear, it frees the heap block at 0x8038A400
 * (under the lock queue 0x80152770) if the byte 0x8011ED04 is set, clears that
 * byte, calls sync_maxpath_to_checkpoint (0x800A133C) and sets 0x801174C0. With
 * on clear and 0x801174C0 set, it does the same free using byte 0x8011ED00 and
 * clears 0x801174C0.
 *
 * ROM: 0x800C8FA4 (316 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_display_enable(s32 on);

/* display_enable @ 0x800C8FA4 */
void pp_display_enable(s32 on)
{
    {
        if (on)
            {
                if (LD(g_display.enabled) == 0)
                    {
                        if (LD(pp_ovl_flag_b))
                            {
                                rom_osRecvMesg(0x80152770u, 0, 1);
                                heap_free(0x8038A400u, 0);
                                rom_osSendMesg(0x80152770u, 0, 0);
                                ST(pp_ovl_flag_b, 0);
                            }
                        sync_maxpath_to_checkpoint();
                        ST(g_display.enabled, 1);
                    }
            }
        else
            if (LD(g_display.enabled))
                {
                    if (LD(pp_ovl_flag_a))
                        {
                            rom_osRecvMesg(0x80152770u, 0, 1);
                            heap_free(0x8038A400u, 0);
                            rom_osSendMesg(0x80152770u, 0, 0);
                            ST(pp_ovl_flag_a, 0);
                        }
                    ST(g_display.enabled, 0);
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
