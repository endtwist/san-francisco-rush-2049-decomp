/*
 * sndSeqMute — MusyX API: sets a sequence's track mask (seqMute) under the
 * engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x800190AC (152 bytes)  seqMute
 * ROM: 0x80019144 (80 bytes)  sndSeqMute
 */
#include "pp_rt.h"

static u32 pp_seqGetPrivateId(u32 identifier);
static void pp_seqMute(u32 identifier, u32 first, u32 second);
void pp_sndSeqMute(u32 identifier, u32 first, u32 second);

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

static void pp_seqMute(u32 identifier, u32 first, u32 second)
{
    {
        u32 index;
        index = pp_seqGetPrivateId(identifier);
        if (index != 4294967295u)
            {
                if ((index & 2147483648u) == 0)
                    {
                        pp_st_u32(0x80043EB8u + index * 4088u + 272 /*SequenceContext.first110*/, first);
                        pp_st_u32(0x80043EB8u + index * 4088u + 276 /*SequenceContext.second114*/, second);
                    }
                else
                    {
                        index = index & 2147483647u;
                        pp_st_u32(0x80043EB8u + index * 4088u + 4068 /*SequenceContext.firstFE4*/, first);
                        pp_st_u32(0x80043EB8u + index * 4088u + 4072 /*SequenceContext.secondFE8*/, second);
                        pp_st_u8(0x80043EB8u + index * 4088u + 4078 /*SequenceContext.flagsFEE*/, (u8)(pp_ld_u8(0x80043EB8u + index * 4088u + 4078 /*SequenceContext.flagsFEE*/) | 16));
                    }
            }
    }
}

void pp_sndSeqMute(u32 identifier, u32 first, u32 second)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_seqMute(identifier, first, second);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
    }
}

PPRet pp_thunk_sndSeqMute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqMute(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqMute = { "sndSeqMute", 0x80019144u, "iii", 'v', 32, pp_thunk_sndSeqMute, 'g' };
