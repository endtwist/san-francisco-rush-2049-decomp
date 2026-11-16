/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AB638
 *   ROM addr : 0x800AB638   size: 212 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800AB638.c (byte-matched; lock src/blob/func_800AB638.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AB638.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AB638(void);

/* func_800AB638 @ 0x800AB638: mechanically ported by port.py */
void pp_func_800AB638(void)
{
    {
        u32 header = (u32)(pp_ld_u32(0x801526DCu));
        pp_st_u32(0x801526F0u, header);
        pp_st_u32(0x80152034u, ((u32)((((u32)(header) + (u32)(1) * 16u)))));
        pp_st_u32(0x80124EECu, ((u32)(pp_ld_u32(0x80152034u)) + (u32)((((s32)(pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(0) * 2u)))) * 132)) * 1u));
        pp_st_u32(0x801497F8u, ((u32)(pp_ld_u32(0x80124EECu)) + (u32)((((s32)(pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(1) * 2u)))) * 20)) * 1u));
        pp_st_u32(0x8015201Cu, ((u32)(pp_ld_u32(0x801497F8u)) + (u32)((((s32)(pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(2) * 2u)))) * 24)) * 1u));
        pp_st_u32(0x801525ECu, ((u32)(pp_ld_u32(0x8015201Cu)) + (u32)((((s32)(pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(3) * 2u)))) * 8)) * 1u));
        pp_st_u16(0x8015267Cu, pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(4) * 2u)));
        pp_st_u32(0x80152568u, ((u32)(pp_ld_u32(0x801525ECu)) + (u32)((((s32)(pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(4) * 2u)))) * 32)) * 1u));
        pp_st_u32(0x80152460u, ((u32)(pp_ld_u32(0x80152568u)) + (u32)(((s32)(pp_ld_u16(((header + 0 /*Header.count*/) + (u32)(5) * 2u))))) * 1u));
    }
}

PPRet pp_thunk_func_800AB638(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AB638();
    return r;
}
const PPPortInfo pp_info_func_800AB638 = { "func_800AB638", 0x800AB638u, "", 'v', 32, pp_thunk_func_800AB638, 'g' };
