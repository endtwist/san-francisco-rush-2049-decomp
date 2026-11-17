/*
 * road_tables_init — sets up pointers to the road data tables.
 *
 * The road header at 0x801526DC holds six counts. The tables follow it
 * back to back: 132-byte records (0x80152034), 20-byte records (0x80124EEC),
 * 24-byte (0x801497F8), 8-byte (0x8015201C), 32-byte (0x801525EC, count also
 * stored at 0x8015267C) and a byte table (0x80152568). The last pointer is
 * 0x80152460 and the header pointer is also kept at 0x801526F0.
 *
 * ROM: 0x800AB638 (212 bytes)
 */
#include "pp_rt.h"

void pp_road_tables_init(void);

/* road_tables_init @ 0x800AB638 */
void pp_road_tables_init(void)
{
    {
        u32 header = pp_ld_u32(0x801526DCu);
        pp_st_u32(0x801526F0u, header);
        pp_st_u32(0x80152034u, header + 1 * 16u);
        pp_st_u32(0x80124EECu, pp_ld_u32(0x80152034u) + (u32)(pp_ld_u16(header + 0 /*Header.count*/ + 0 * 2u) * 132) * 1u);
        pp_st_u32(0x801497F8u, pp_ld_u32(0x80124EECu) + (u32)(pp_ld_u16(header + 0 /*Header.count*/ + 1 * 2u) * 20) * 1u);
        pp_st_u32(0x8015201Cu, pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(header + 0 /*Header.count*/ + 2 * 2u) * 24) * 1u);
        pp_st_u32(0x801525ECu, pp_ld_u32(0x8015201Cu) + (u32)(pp_ld_u16(header + 0 /*Header.count*/ + 3 * 2u) * 8) * 1u);
        pp_st_u16(0x8015267Cu, pp_ld_u16(header + 0 /*Header.count*/ + 4 * 2u));
        pp_st_u32(0x80152568u, pp_ld_u32(0x801525ECu) + (u32)(pp_ld_u16(header + 0 /*Header.count*/ + 4 * 2u) * 32) * 1u);
        pp_st_u32(0x80152460u, pp_ld_u32(0x80152568u) + (u32)(s32)pp_ld_u16(header + 0 /*Header.count*/ + 5 * 2u) * 1u);
    }
}

PPRet pp_thunk_road_tables_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_road_tables_init();
    return r;
}
const PPPortInfo pp_info_road_tables_init = { "road_tables_init", 0x800AB638u, "", 'v', 32, pp_thunk_road_tables_init, 'g' };
