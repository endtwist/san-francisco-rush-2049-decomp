/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B7438
 *   ROM addr : 0x800B7438   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_func_800B7438/group.c (byte-matched; lock src/blob/groups/codex_func_800B7438/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B7438.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800B73E4(void);
void pp_func_800B7438(s32 arg0);

static /* func_800B73E4 @ 0x800B73E4: mechanically ported by port.py */
void pp_func_800B73E4(void)
{
    {
        s32 i;
        if ((((s32)(pp_ld_s8(0x801147C4u))) == 0))
            {
                pp_st_s8(0x801147C4u, ((s8)(1)));
                for ((i = (s32)(0)); (i < 10); (i++))
                    pp_st_s32((0x801551E8u + (u32)(i) * 4u), 0);
            }
    }
}

/* func_800B7438 @ 0x800B7438: mechanically ported by port.py */
void pp_func_800B7438(s32 arg0)
{
    {
        u32 p;
        if ((((s32)(pp_ld_s8(0x801147C4u))) == 0))
            {
                pp_func_800B73E4();
            }
        for ((p = (u32)(0x801551E8u)); ; )
            {
                if ((pp_ld_s32(p) == 0))
                    {
                        pp_st_s32(p, arg0);
                        break;
                    }
                ({ u32 _o = p; p += 4u; _o; });
                if ((p == 0x80155210u))
                    break;
            }
    }
}

PPRet pp_thunk_func_800B7438(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B7438((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B7438 = { "func_800B7438", 0x800B7438u, "i", 'v', 32, pp_thunk_func_800B7438, 'g' };
