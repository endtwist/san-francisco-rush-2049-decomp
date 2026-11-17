/*
 * seqMute — MusyX sequencer: sets a sequence's 64-bit track mask.
 *
 * Stores `first` and `second` in the instance's mask words (offsets 0x110
 * and 0x114). For a crossfade request that is still waiting for its sync
 * marker (id with bit 31) they go into the stored request instead and its
 * mute flag is set.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x800190AC (152 bytes)  seqMute
 */
#include "pp_rt.h"

static u32 pp_seqGetPrivateId(u32 identifier);
void pp_seqMute(u32 identifier, u32 first, u32 second);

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

void pp_seqMute(u32 identifier, u32 first, u32 second)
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

PPRet pp_thunk_seqMute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqMute(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_seqMute = { "seqMute", 0x800190ACu, "iii", 'v', 32, pp_thunk_seqMute, 'g' };
