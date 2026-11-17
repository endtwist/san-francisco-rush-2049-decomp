/*
 * sndSeqContinue — MusyX API: resumes a sequence (seqContinue) under the
 * engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018FEC (128 bytes)  seqContinue
 * ROM: 0x8001906C (64 bytes)  sndSeqContinue
 */
#include "pp_rt.h"

static u32 pp_seqGetPrivateId(u32 identifier);
static void pp_seqContinue(u32 identifier);
void pp_sndSeqContinue(u32 identifier);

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

static void pp_seqContinue(u32 identifier)
{
    {
        u32 index;
        index = pp_seqGetPrivateId(identifier);
        if (index != 4294967295u)
            {
                if ((index & 2147483648u) == 0)
                    {
                        pp_st_u8(0x80043EB8u + index * 4088u + 4032 /*SequenceContext.activeFC0*/, 1);
                    }
                else
                    {
                        pp_st_u8(0x80043EB8u + (index & 2147483647u) * 4088u + 4078 /*SequenceContext.flagsFEE*/, (u8)(pp_ld_u8(0x80043EB8u + (index & 2147483647u) * 4088u + 4078 /*SequenceContext.flagsFEE*/) & ~8));
                    }
            }
    }
}

void pp_sndSeqContinue(u32 identifier)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_seqContinue(identifier);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
    }
}

PPRet pp_thunk_sndSeqContinue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqContinue(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqContinue = { "sndSeqContinue", 0x8001906Cu, "i", 'v', 32, pp_thunk_sndSeqContinue, 'g' };
