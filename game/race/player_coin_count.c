/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_coin_count
 *   ROM addr : 0x800B78F0   size: 336 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B78F0.c (byte-matched; lock src/blob/func_800B78F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/player_coin_count.c (see docs/058). */
#include "pp_rt.h"

u8 pp_player_coin_count(s32 index, s32 lane);

/* player_coin_count @ 0x800B78F0: mechanically ported by port.py */
u8 pp_player_coin_count(s32 index, s32 lane)
{
    {
        s32 mode = pp_ld_s8(0x8014978Cu);
        u32 bits;
        if (mode >= 0 && mode < 6)
            {
                u32 player = 0x8014A118u + (u32)index * 76u;
                u32 resource;
                u32 record;
                if (pp_ld_u32(player + 72 /*Player.handle*/) == 0)
                    pp_st_u32(player + 72 /*Player.handle*/, 0x80146150u + pp_ld_u8(player + 1 /*Player.selector*/) * 4u);
                resource = pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/);
                if (resource == 0)
                    return 16;
                record = pp_ld_u32(resource + 0 /*Resource.data*/) + 140 * 1u + (u32)mode * 96u;
                bits = pp_ld_u16(record + 92 /*Record96.bits*/);
            }
        else
            if (mode >= 14 && mode < 18)
                {
                    u32 player = 0x8014A118u + (u32)index * 76u;
                    u32 record;
                    if (pp_ld_u32(player + 72 /*Player.handle*/) == 0)
                        pp_st_u32(player + 72 /*Player.handle*/, 0x80146150u + pp_ld_u8(player + 1 /*Player.selector*/) * 4u);
                    record = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + 396 * 1u + (u32)mode * 64u;
                    bits = pp_ld_u16(record + 60 /*Record64.bits*/);
                }
            else
                bits = 0;
        if (lane != 0)
            {
                u32 mask;
                if (lane == 1)
                    mask = 65280;
                else
                    mask = 255;
                bits = bits & mask;
            }
        return (u8)pp_call_i(0x800B78A4u, "ii", "unl_bitcount", 2, pp_ai(bits), pp_ai(16));
    }
}

PPRet pp_thunk_player_coin_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_player_coin_count((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_coin_count = { "player_coin_count", 0x800B78F0u, "ii", 'i', 8, pp_thunk_player_coin_count, 'g' };
