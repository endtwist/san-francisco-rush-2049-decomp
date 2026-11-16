/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : place_cars_in_order   ROM addr : 0x800F54C0   size: 544 bytes
 *   source   : cloud/work/near_miss_B56/place_cars_in_order_accumulate.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/place_cars_in_order.c. */
#include "pp_rt.h"

void pp_place_cars_in_order(void);

/* place_cars_in_order @ 0x800F54C0: mechanically ported by port.py */
void pp_place_cars_in_order(void)
{
    {
        s32 player;
        s32 which;
        s32 table = (s32)(((s32)(pp_ld_s8(0x8014978Cu))));
        s32 refresh = (s32)(((s32)(pp_ld_s8(0x8014978Cu))));
        u32 record;
        u32 stats;
        if (pp_ld_s8(0x80152570u))
            {
                (table = (s32)((s32)table + (s32)(6)));
                (refresh = (s32)((s32)refresh + (s32)(19)));
            }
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
                            (stats = (u32)(((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)((table * 96)) * 1u)) + (u32)(140) * 1u)));
                        else
                            (stats = (u32)(((u32)(0x80150F88u) + (u32)((table * 96)) * 1u)));
                        ({ u32 _t1 = ((u32)((((u32)(stats) + (u32)(88) * 1u)))); pp_st_u32(_t1, pp_cv_u32((f32)pp_ld_u32(_t1) + (f32)((pp_ld_f32(((0x80152818u + (u32)(pp_ld_u8((record + 0 /*Player.index*/))) * 952u) + 264 /*Model952.distance*/)) / 0x1.0800000000000p+9f)))); });
                    }
                pp_call_v(0x800CD8ECu, "ii", "func_800CD8EC", 2, pp_ai((u32)(pp_ld_u32((record + 72 /*Player.handle*/)))), pp_ai((u32)(((u8)(refresh)))));
            }
    }
}

PPRet pp_thunk_place_cars_in_order(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_place_cars_in_order();
    return r;
}
const PPPortInfo pp_info_place_cars_in_order = { "place_cars_in_order", 0x800F54C0u, "", 'v', 32, pp_thunk_place_cars_in_order, 'g' };
