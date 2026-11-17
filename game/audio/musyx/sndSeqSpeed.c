/*
 * sndSeqSpeed — MusyX API: sets a sequence's speed (seqSpeed) under the
 * engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018F20 (132 bytes)  seqSpeed
 * ROM: 0x80018FA4 (72 bytes)  sndSeqSpeed
 */
#include "pp_rt.h"

static u32 pp_seqGetPrivateId(u32 identifier);
static void pp_seqSpeed(u32 identifier, u16 value);
void pp_sndSeqSpeed(u32 identifier, u16 value);

static u32 pp_seqGetPrivateId(u32 identifier)
{
    {
        s32 i;
        for (i = 0; i < 8; ++i)
            {
                if (pp_ld_u8(0x80043EB8u + (u32)i * 4088u + 4033 /*SequenceContext.inactiveFC1*/) == 0 && pp_ld_u32(0x80043EB8u + (u32)i * 4088u + 0 /*SequenceContext.identifier*/) == (identifier & 2147483647u))
                    {
                        return (identifier & 2147483648u) | (u32)i;
                    }
            }
        return 4294967295u;
    }
}

static void pp_seqSpeed(u32 identifier, u16 value)
{
    {
        u32 index;
        index = pp_seqGetPrivateId(identifier);
        if (index != 4294967295u)
            {
                if ((index & 2147483648u) == 0)
                    {
                        pp_st_u16(0x80043EB8u + index * 4088u + 4034 /*SequenceContext.valueFC2*/, value);
                    }
                else
                    {
                        index = index & 2147483647u;
                        pp_st_u16(0x80043EB8u + index * 4088u + 4076 /*SequenceContext.valueFEC*/, value);
                        pp_st_u8(0x80043EB8u + index * 4088u + 4078 /*SequenceContext.flagsFEE*/, (u8)(pp_ld_u8(0x80043EB8u + index * 4088u + 4078 /*SequenceContext.flagsFEE*/) | 32));
                    }
            }
    }
}

void pp_sndSeqSpeed(u32 identifier, u16 value)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_seqSpeed(identifier, value);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
    }
}

PPRet pp_thunk_sndSeqSpeed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqSpeed(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqSpeed = { "sndSeqSpeed", 0x80018FA4u, "ii", 'v', 32, pp_thunk_sndSeqSpeed, 'g' };
