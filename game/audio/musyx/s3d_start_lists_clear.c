/*
 * s3d_start_lists_clear — MusyX 3D sound: zeroes the group count
 * (0x8004FF20), start-queue entry count (0x800502A8) and running-list entry
 * count (0x80050430).
 *
 * ROM: 0x8001D928 (28 bytes)
 */
#include "pp_rt.h"

void pp_s3d_start_lists_clear(void);

void pp_s3d_start_lists_clear(void)
{
    {
        pp_st_u8(0x8004FF20u, 0);
        pp_st_u8(0x800502A8u, 0);
        pp_st_u8(0x80050430u, 0);
    }
}

PPRet pp_thunk_s3d_start_lists_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_start_lists_clear();
    return r;
}
const PPPortInfo pp_info_s3d_start_lists_clear = { "s3d_start_lists_clear", 0x8001D928u, "", 'v', 32, pp_thunk_s3d_start_lists_clear, 'g' };
