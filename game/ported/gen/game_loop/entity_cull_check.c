/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_cull_check
 *   ROM addr : 0x80096A00   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/entity_cull_check.c (byte-matched; lock src/blob/entity_cull_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_cull_check.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_cull_check(u32 start, u32 end, s32 base);

/* entity_cull_check @ 0x80096A00: mechanically ported by port.py */
void pp_entity_cull_check(u32 start, u32 end, s32 base)
{
    {
        u32 gfx;
        u8 cmd;
        u8 next;
        u32 val;
        s32 off;
        for ((gfx = (u32)(start)); (gfx < end); ({ u32 _o = gfx; gfx += 8u; _o; }))
            {
                (cmd = (u8)(((u8)((((pp_ld_u32((gfx + 0 /*Gfx.w0*/)) & 4278190080u)) >> 24)))));
                if (((((((((s32)(cmd)) & 192)) != 64) && (((((s32)(cmd)) & 192)) != 128)) && (((((s32)(cmd)) < 9) || (((s32)(cmd)) >= 64)))) && (((((s32)(cmd)) < 192) || (((s32)(cmd)) >= 214)))))
                    {
                        (next = (u8)(((u8)((((pp_ld_u32(((gfx + (u32)(1) * 8u) + 0 /*Gfx.w0*/)) & 4278190080u)) >> 24)))));
                        if ((((s32)(cmd)) == 253))
                            {
                                (off = (s32)(base));
                                (val = (u32)((((pp_ld_u32((gfx + 4 /*Gfx.w1*/)) & ((u32)(251658240)))) | ((((pp_ld_u32((gfx + 4 /*Gfx.w1*/)) + ((u32)(off)))) & ((u32)(16777215)))))));
                                pp_st_u32((gfx + 4 /*Gfx.w1*/), val);
                            }
                        if (((((s32)(cmd)) == 225) && (((s32)(next)) == 4)))
                            {
                                (off = (s32)(base));
                                (val = (u32)((((pp_ld_u32((gfx + 4 /*Gfx.w1*/)) & ((u32)(251658240)))) | ((((pp_ld_u32((gfx + 4 /*Gfx.w1*/)) + ((u32)(off)))) & ((u32)(16777215)))))));
                                pp_st_u32((gfx + 4 /*Gfx.w1*/), val);
                            }
                    }
            }
    }
}

PPRet pp_thunk_entity_cull_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_cull_check((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_entity_cull_check = { "entity_cull_check", 0x80096A00u, "iii", 'v', 32, pp_thunk_entity_cull_check, 'g' };
