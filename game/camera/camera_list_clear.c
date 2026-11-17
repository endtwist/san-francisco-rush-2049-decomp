/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_list_clear
 *   ROM addr : 0x800BB7F4   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800BB7F4.c (byte-matched; lock src/blob/func_800BB7F4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/camera_list_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_list_clear(void);

/* camera_list_clear @ 0x800BB7F4: mechanically ported by port.py */
void pp_camera_list_clear(void)
{
    {
        s32 i;
        for (i = 0; i < 30; i++)
            {
                pp_st_s32(0x8013C300u + (u32)i * 4u, 0);
            }
        pp_st_s32(0x8013F1DCu, 0);
    }
}

PPRet pp_thunk_camera_list_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_list_clear();
    return r;
}
const PPPortInfo pp_info_camera_list_clear = { "camera_list_clear", 0x800BB7F4u, "", 'v', 32, pp_thunk_camera_list_clear, 'g' };
