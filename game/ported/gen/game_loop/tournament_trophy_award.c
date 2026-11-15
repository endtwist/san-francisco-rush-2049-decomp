/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : tournament_trophy_award
 *   ROM addr : 0x800DC3F8   size: 388 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/championship_standings/group.c (byte-matched; lock src/blob/groups/championship_standings/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/tournament_trophy_award.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_800DC120(void);
void pp_tournament_trophy_award(u32 out);

static /* func_800DC120 @ 0x800DC120: mechanically ported by port.py */
s32 pp_func_800DC120(void)
{
    {
        u32 bit;
        u32 i;
        s32 sum;
        if ((((s32)(pp_ld_u16(0x801170F0u))) == 0))
            {
                return 0;
            }
        (i = (u32)(((u32)(0))));
        (sum = (s32)(0));
        while ((i < ((u32)(pp_ld_u16(0x801170ECu)))))
            {
                (bit = (u32)(((u32)((((s32)(pp_ld_u8((0x8012E618u + (u32)((i >> 3)) * 1u)))) & ((1 << ((((i & ((u32)(7))))) & 31))))))));
                (i++);
                while ((bit >= ((u32)(((1 << ((((s32)(pp_ld_u16(0x801170F0u)))) & 31)))))))
                    {
                        (bit = (u32)((u32)bit >> (((((s32)(pp_ld_u16(0x801170F0u)))) & 31))));
                    }
                (sum = (s32)((u32)sum + (u32)(bit)));
            }
        return sum;
    }
}

/* tournament_trophy_award @ 0x800DC3F8: mechanically ported by port.py */
void pp_tournament_trophy_award(u32 out)
{
    {
        u32 sum;
        u16 i;
        u16 j;
        u16 n;
        u16 total;
        u16 k;
        u8 acc;
        u32 p;
        s32 b;
        (sum = (u32)(((u32)(pp_func_800DC120()))));
        (i = (u16)(pp_ld_u16(0x801170ECu)));
        for ((j = (u16)(((u16)(0)))); (((s32)(j)) < ((s32)(pp_ld_u16(0x801170F0u)))); (((j++), (i++)), (sum = (u32)((u32)sum >> (1)))))
            {
                (p = (u32)((0x8012E618u + (u32)((((s32)(i)) >> 3)) * 1u)));
                (b = (s32)((((s32)(i)) & 7)));
                ({ u32 _t1 = p; pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) & (s32)((~((1 << ((b) & 31))))))); });
                ({ u32 _t2 = p; pp_st_u8(_t2, (u8)((u32)pp_ld_u8(_t2) | (u32)((((sum & ((u32)(1)))) << ((b) & 31))))); });
            }
        (total = (u16)(((u16)((((s32)(pp_ld_u16(0x801170ECu))) + ((s32)(pp_ld_u16(0x801170F0u))))))));
        (n = (u16)(((u16)(0))));
        (i = (u16)(((u16)(0))));
        (k = (u16)(((u16)(0))));
        (acc = (u8)(((u8)(0))));
        for (; (((s32)(i)) < ((s32)(total))); (i++))
            {
                (acc = (u8)((s32)acc | (s32)((((((((s32)(pp_ld_u8((0x8012E618u + (u32)((((s32)(i)) >> 3)) * 1u)))) >> ((((((s32)(i)) & 7))) & 31))) & 1)) << ((((s32)(k))) & 31)))));
                if ((((s32)(k)) == 4))
                    {
                        pp_st_u8((out + (u32)((n++)) * 1u), pp_ld_u8((pp_ld_u32(0x80116FE4u) + (u32)(acc) * 1u)));
                        (acc = (u8)(((u8)(0))));
                        (k = (u16)(((u16)(0))));
                    }
                else
                    {
                        (k++);
                    }
            }
        if ((((s32)(k)) != 0))
            {
                pp_st_u8((out + (u32)((n++)) * 1u), pp_ld_u8((pp_ld_u32(0x80116FE4u) + (u32)(acc) * 1u)));
            }
        pp_st_u8((out + (u32)(n) * 1u), ((u8)(0)));
    }
}

PPRet pp_thunk_tournament_trophy_award(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tournament_trophy_award((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tournament_trophy_award = { "tournament_trophy_award", 0x800DC3F8u, "i", 'v', 32, pp_thunk_tournament_trophy_award, 'g' };
