/*
 * ui_dl_end — closes the 2D display list.
 *
 * Appends the end-of-list word, clears the write cursor 0x80149438 and returns the start address of the finished list (0x80124FE8 + 19200 * buffer index).
 * Returns 0 when no list was open.
 *
 * ROM: 0x800A48C8 (108 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_ui_dl_end(void);

u32 pp_ui_dl_end(void)
{
    {
        s32 temp_v0;
        u32 new_var;
        new_var = (u32)(LD(arr_8012E690, 4, x) * 19200) * 1u + 0x80124FE8u;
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
