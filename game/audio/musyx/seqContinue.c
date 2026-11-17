/*
 * seqContinue — MusyX sequencer: resumes a paused sequence.
 *
 * Sequence instances are 0xFF8-byte contexts, eight of them from 0x80043EB8.
 * A running instance gets its play flag set again. If the id has bit 31 set
 * (a crossfade request still waiting for its sync marker) the pause bit of
 * the stored request is cleared instead. Unknown ids are ignored.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018FEC (128 bytes)  seqContinue
 */
#include "pp_rt.h"

static u32 pp_seqGetPrivateId(u32 identifier);
void pp_seqContinue(u32 identifier);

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

void pp_seqContinue(u32 identifier)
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

PPRet pp_thunk_seqContinue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqContinue(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seqContinue = { "seqContinue", 0x80018FECu, "i", 'v', 32, pp_thunk_seqContinue, 'g' };
