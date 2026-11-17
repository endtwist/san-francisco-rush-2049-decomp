/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_start
 *   ROM addr : 0x800A48C8   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_start.c (byte-matched; lock src/blob/audio_start.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/ui_dl_end.c (see docs/058). */
#include "pp_rt.h"

u32 pp_ui_dl_end(void);

/* audio_start @ 0x800A48C8: mechanically ported by port.py */
u32 pp_ui_dl_end(void)
{
    {
        s32 temp_v0;
        u32 new_var;
        new_var = (u32)(pp_ld_s32(0x8012E6C0u) * 19200) * 1u + 0x80124FE8u;
        do
            {
                temp_v0 = pp_ld_s32(0x80149438u);
                if (pp_ld_s32(0x80149438u) == 0)
                    {
                        return 0;
                    }
                pp_st_s32(0x80149438u, temp_v0 + 8);
                pp_st_s32((u32)temp_v0 + 0 * 1u, (s32)3741319168u);
                pp_st_s32((u32)temp_v0 + 4 * 1u, 0);
            }
        while (0);
        pp_st_s32(0x80149438u, 0);
        return new_var;
    }
}

PPRet pp_thunk_ui_dl_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_ui_dl_end();
    return r;
}
const PPPortInfo pp_info_ui_dl_end = { "ui_dl_end", 0x800A48C8u, "", 'i', 32, pp_thunk_ui_dl_end, 'g' };
