/*
 * camera_list_clear — empties the camera list.
 *
 * Clears the 30-entry camera pointer list at 0x8013C300 and its count at
 * 0x8013F1DC.
 *
 * ROM: 0x800BB7F4 (64 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_camera_list_clear(void);

/* camera_list_clear @ 0x800BB7F4 */
void pp_camera_list_clear(void)
{
    {
        s32 i;
        for (i = 0; i < 30; i++)
            {
                pp_st_s32(0x8013C300u + (u32)i * 4u, 0);
            }
        ST(camera_list.count, 0);
    }
}

PPRet pp_thunk_camera_list_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_list_clear();
    return r;
}
const PPPortInfo pp_info_camera_list_clear = { "camera_list_clear", 0x800BB7F4u, "", 'v', 32, pp_thunk_camera_list_clear, 'g' };
