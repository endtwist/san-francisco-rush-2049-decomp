/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : graphics_chunk   ROM addr : 0x800F497C   size: 528 bytes
 *   source   : cloud/work/near_miss_B61/graphics_chunk_O2.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/graphics_chunk.c. */
#include "pp_rt.h"

void pp_graphics_chunk(void);

/* graphics_chunk @ 0x800F497C: mechanically ported by port.py */
void pp_graphics_chunk(void)
{
    {
        s32 player;
        s32 which;
        s32 other;
        s32 value;
        s32 table = (s32)((((s32)(pp_ld_s8(0x8014978Cu))) - 6));
        u8 refresh;
        u32 record;
        u32 stats;
        for ((player = (s32)(0)); (player < ((s32)(pp_ld_s16(0x8014A108u)))); (player++))
            {
                (record = (u32)((0x8014A118u + (u32)(player) * 76u)));
                if ((pp_ld_u32((record + 72 /*Player.handle*/)) == ((u32)(0))))
                    pp_st_u32((record + 72 /*Player.handle*/), ((u32)((0x80146150u + (u32)(pp_ld_u8((record + 1 /*Player.selector*/))) * 4u))));
                if ((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) == ((u32)(0))))
                    return;
                for ((which = (s32)(0)); (which < 2); (which++))
                    {
                        if ((which == 0))
                            (stats = (u32)(((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)((table * 12)) * 1u)) + (u32)(1548) * 1u))))));
                        else
                            (stats = (u32)((0x80151578u + (u32)(table) * 12u)));
                        for ((other = (s32)(0)); (other < ((s32)(pp_ld_s16(0x8014A108u)))); (other++))
                            {
                                if ((other != player))
                                    ({ u32 _t1 = (stats + 8 /*Stats12.others*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) + (s32)(((s32)(pp_ld_s8(((0x80149428u + (u32)(player) * 4u) + (u32)(other) * 1u))))))); });
                                (value = (s32)(((s32)(pp_ld_s8(((0x80149428u + (u32)(other) * 4u) + (u32)(player) * 1u))))));
                                ({ u32 _t2 = (stats + 10 /*Stats12.absolute*/); pp_st_u16(_t2, (u16)((s32)pp_ld_u16(_t2) + (s32)(((value >= 0) ? value : (-value))))); });
                            }
                        ({ u32 _t3 = (stats + 4 /*Stats12.count*/); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                        if ((((player == ((s32)(pp_ld_s8(0x80143F54u)))) || (((s32)(pp_ld_s8((0x8012E67Cu + (u32)(player) * 1u)))) == ((s32)(pp_ld_s8((0x8012E67Cu + (u32)(pp_ld_s8(0x80143F54u)) * 1u)))))) || (((s32)(pp_ld_s8((0x80150B68u + (u32)(player) * 1u)))) == 1)))
                            ({ u32 _t4 = (stats + 6 /*Stats12.wins*/); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                    }
                (refresh = (u8)(((u8)(pp_ld_s8(0x8014978Cu)))));
                pp_call_v(0x800CD8ECu, "ii", "func_800CD8EC", 2, pp_ai((u32)(pp_ld_u32((record + 72 /*Player.handle*/)))), pp_ai((u32)(refresh)));
            }
    }
}

PPRet pp_thunk_graphics_chunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_graphics_chunk();
    return r;
}
const PPPortInfo pp_info_graphics_chunk = { "graphics_chunk", 0x800F497Cu, "", 'v', 32, pp_thunk_graphics_chunk, 'g' };
