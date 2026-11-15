/* OVERRIDE (hand fix of the generated port) — wave2/loop.
 *   function : func_800F0F44   ROM addr 0x800F0F44   size 464 bytes
 *   source   : gen/func_800F0F44.c (port.py of cloud/work/ipa-groups/func_800F0F44/f.c, an attempt candidate)
 *   what was wrong (lane F final, docs/116): the source has one indirection too few on two structures of the
 *     ghost-list match loop. The ROM takes R = **0x8014A160 (lw t6, 0xA160; lw s2, 0(t6)) and reads the entry's
 *     record through q = *(o + 4) as *(q) (lw v1, 0(v0) at 0x800F1064: id at +16, name at +18); the port read
 *     *0x8014A160 and q + 16 / q + 18. No captured state reaches the loop (the list head 0x80152028 is 0 in every
 *     dump), so only designed lines (a 7-node list in free RDRAM, mode 2) show it: REF ran cleanly, the old port
 *     disagreed; PASS after the fix.
 *   IPA      : idx arrives in $fp (tools/port2/loop/argmaps.txt).
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

void pp_func_800F0F44(s32 idx);

/* func_800F0F44 @ 0x800F0F44: mechanically ported by port.py */
void pp_func_800F0F44(s32 idx)
{
    {
        u32 r = (u32)(pp_ld_u32(pp_ld_u32(0x8014A160u)));   /* fixed: ROM s2 = **0x8014A160 (0x800F0F48 / 0x800F0F64) */
        u32 sl;
        u32 n;
        u32 o;
        pp_st_s32((0x80146198u + (u32)(idx) * 4u), 0);
        if ((((s32)(pp_ld_s8(((0x80156CF0u + (u32)(idx) * 16u) + (u32)(0) * 1u)))) == 0))
            {
                pp_st_s32((0x801461C0u + (u32)(idx) * 4u), (-4));
                return;
            }
        (sl = (u32)((0x80144030u + (u32)(idx) * 772u)));
        if ((((s32)(pp_ld_s8((sl + 1 /*Slot.b1*/)))) == 0))
            {
                pp_st_s32((0x801461C0u + (u32)(idx) * 4u), (-1));
                return;
            }
        if ((((s32)(pp_ld_s8((sl + 5 /*Slot.b5*/)))) != 0))
            {
                pp_st_s32((0x801461C0u + (u32)(idx) * 4u), (-2));
                return;
            }
        if ((((s32)(pp_ld_s8((sl + 6 /*Slot.b6*/)))) != 0))
            {
                pp_st_s32((0x801461C0u + (u32)(idx) * 4u), (-3));
                return;
            }
        pp_st_s32((0x801461C0u + (u32)(idx) * 4u), 0);
        if ((pp_ld_s32(0x8014A110u) == 2))
            {
                for ((n = (u32)(pp_ld_u32(0x80152028u))); (n != ((u32)(0))); (n = (u32)(((u32)(pp_ld_u32((o + 0 /*Obj.next*/)))))))
                    {
                        (o = (u32)(((u32)(pp_ld_u32(n)))));
                        if ((pp_ld_u32((o + 4 /*Obj.q*/)) == ((u32)(0))))
                            continue;
                        if ((((s32)(pp_ld_u8((pp_ld_u32(pp_ld_u32((o + 4 /*Obj.q*/))) + 16 /*Q.id*/)))) != idx))
                            continue;
                        if ((((s32)(pp_ld_s8(0x8014978Cu))) != ((s32)(pp_ld_s8((o + 8 /*Obj.b8*/))))))
                            continue;
                        if ((((s32)(pp_ld_s8(0x80152570u))) != ((s32)(pp_ld_u8((o + 9 /*Obj.b9*/))))))
                            continue;
                        if ((((s32)pp_call_i(0x800950ACu, "iii", "func_800950AC", 3, pp_ai((u32)(((u32)((pp_ld_u32(pp_ld_u32((o + 4 /*Obj.q*/))) + 18 /*Q.name*/))))), pp_ai((u32)(((u32)((pp_ld_u32(pp_ld_u32((r + 8 /*Ref.qq*/))) + 18 /*Q.name*/))))), pp_ai((u32)(14)))) != 0))
                            continue;
                        pp_st_s32((0x80146198u + (u32)(idx) * 4u), ((s32)(n)));
                        if ((((((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)((o + 10 /*Obj.pos*/))))), pp_ai((u32)(((u32)((r + 20 /*Ref.pos*/))))))) == 0) && (pp_ld_s32((o + 24 /*Obj.w24*/)) == pp_ld_s32((r + 12 /*Ref.w12*/)))) && (pp_ld_s32((o + 28 /*Obj.w28*/)) == pp_ld_s32((r + 16 /*Ref.w16*/)))))
                            pp_st_s32((0x801461C0u + (u32)(idx) * 4u), 1);
                        else
                            pp_st_s32((0x801461C0u + (u32)(idx) * 4u), 2);
                    }
            }
    }
}

PPRet pp_thunk_func_800F0F44(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F0F44((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F0F44 = { "func_800F0F44", 0x800F0F44u, "i", 'v', 32, pp_thunk_func_800F0F44, 'o' };
