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
#include "rom_calls.h"

void pp_display_enable(s32 on);

/* display_enable @ 0x800C8FA4 */
void pp_display_enable(s32 on)
{
    {
        if (on)
            {
                if (pp_ld_s32(0x801174C0u) == 0)
                    {
                        if (pp_ld_s8(0x8011ED04u))
                            {
                                rom_osRecvMesg(0x80152770u, 0, 1);
                                heap_free(0x8038A400u, 0);
                                rom_osSendMesg(0x80152770u, 0, 0);
                                pp_st_s8(0x8011ED04u, 0);
                            }
                        sync_maxpath_to_checkpoint();
                        pp_st_s32(0x801174C0u, 1);
                    }
            }
        else
            if (pp_ld_s32(0x801174C0u))
                {
                    if (pp_ld_s8(0x8011ED00u))
                        {
                            rom_osRecvMesg(0x80152770u, 0, 1);
                            heap_free(0x8038A400u, 0);
                            rom_osSendMesg(0x80152770u, 0, 0);
                            pp_st_s8(0x8011ED00u, 0);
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
