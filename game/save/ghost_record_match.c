/*
 * ghost_record_match — matches ghost slot `idx` against the ghost list.
 *
 * Clears the match entry 0x80146198[idx] and sets the status
 * 0x801461C0[idx]: -4 when the s8 at 0x80156CF0[idx * 16] is 0, -1 when the
 * slot (0x80144030 + idx * 772) has byte 1 clear, -2 when its byte 5 is set,
 * -3 when its byte 6 is set. Otherwise the status starts at 0 and, only in
 * mode 2 (0x8014A110), the ghost list at 0x80152028 is scanned for entries
 * whose record has id idx, whose bytes match 0x8014978C and 0x80152570, and
 * whose 14-byte name equals that of the reference reached through
 * **0x8014A160. Each match is stored in 0x80146198[idx] and the status is
 * set to 1 when the position string and the two words also equal the
 * reference's, else 2. The scan does not stop at the first match, so the
 * last matching entry wins.
 *
 * ROM: 0x800F0F44 (464 bytes)
 */
#include "pp_rt.h"

void pp_ghost_record_match(s32 idx);

void pp_ghost_record_match(s32 idx)
{
    {
        u32 r = pp_ld_u32(pp_ld_u32(0x8014A160u));   /* double indirection: the reference is **0x8014A160 */
        u32 sl;
        u32 n;
        u32 o;
        pp_st_s32(0x80146198u + (u32)idx * 4u, 0);
        if (pp_ld_s8(0x80156CF0u + (u32)idx * 16u + 0 * 1u) == 0)
            {
                pp_st_s32(0x801461C0u + (u32)idx * 4u, -4);
                return;
            }
        sl = 0x80144030u + (u32)idx * 772u;
        if (pp_ld_s8(sl + 1 /*Slot.b1*/) == 0)
            {
                pp_st_s32(0x801461C0u + (u32)idx * 4u, -1);
                return;
            }
        if (pp_ld_s8(sl + 5 /*Slot.b5*/) != 0)
            {
                pp_st_s32(0x801461C0u + (u32)idx * 4u, -2);
                return;
            }
        if (pp_ld_s8(sl + 6 /*Slot.b6*/) != 0)
            {
                pp_st_s32(0x801461C0u + (u32)idx * 4u, -3);
                return;
            }
        pp_st_s32(0x801461C0u + (u32)idx * 4u, 0);
        if (pp_ld_s32(0x8014A110u) == 2)
            {
                for (n = pp_ld_u32(0x80152028u); n != 0; n = pp_ld_u32(o + 0 /*Obj.next*/))
                    {
                        o = pp_ld_u32(n);
                        if (pp_ld_u32(o + 4 /*Obj.q*/) == 0)
                            continue;
                        if (pp_ld_u8(pp_ld_u32(pp_ld_u32(o + 4 /*Obj.q*/)) + 16 /*Q.id*/) != idx)
                            continue;
                        if (pp_ld_s8(0x8014978Cu) != pp_ld_s8(o + 8 /*Obj.b8*/))
                            continue;
                        if (pp_ld_s8(0x80152570u) != pp_ld_u8(o + 9 /*Obj.b9*/))
                            continue;
                        if ((s32)pp_call_i(0x800950ACu, "iii", "strncmp", 3, pp_ai(pp_ld_u32(pp_ld_u32(o + 4 /*Obj.q*/)) + 18 /*Q.name*/), pp_ai(pp_ld_u32(pp_ld_u32(r + 8 /*Ref.qq*/)) + 18 /*Q.name*/), pp_ai(14)) != 0)
                            continue;
                        pp_st_s32(0x80146198u + (u32)idx * 4u, (s32)n);
                        if ((s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(o + 10 /*Obj.pos*/), pp_ai(r + 20 /*Ref.pos*/)) == 0 && pp_ld_s32(o + 24 /*Obj.w24*/) == pp_ld_s32(r + 12 /*Ref.w12*/) && pp_ld_s32(o + 28 /*Obj.w28*/) == pp_ld_s32(r + 16 /*Ref.w16*/))
                            pp_st_s32(0x801461C0u + (u32)idx * 4u, 1);
                        else
                            pp_st_s32(0x801461C0u + (u32)idx * 4u, 2);
                    }
            }
    }
}

PPRet pp_thunk_ghost_record_match(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_record_match((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_record_match = { "ghost_record_match", 0x800F0F44u, "i", 'v', 32, pp_thunk_ghost_record_match, 'o' };
