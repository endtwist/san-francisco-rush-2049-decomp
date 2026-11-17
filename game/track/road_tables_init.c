/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : road_tables_init
 *   ROM addr : 0x800AB638   size: 212 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800AB638.c (byte-matched; lock src/blob/func_800AB638.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/road_tables_init.c (see docs/058). */
#include "pp_rt.h"

void pp_road_tables_init(void);

/* road_tables_init @ 0x800AB638: mechanically ported by port.py */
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
