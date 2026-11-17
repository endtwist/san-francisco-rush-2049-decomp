/*
 * seqVolume — MusyX sequencer: sets or fades a sequence's volume.
 *
 * For a running sequence calls synthVolume() for its volume group with the
 * given duration and mode, and then for each distinct group in its 64-entry
 * track-group map. For a crossfade request still waiting (id with bit 31)
 * the mode decides what is stored in the request: 0 the value, 1 cancels it,
 * 2 the value plus a flag, 3 the value plus another flag.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80019194 (476 bytes)  seqVolume
 */
#include "pp_rt.h"

static u32 pp_seqGetPrivateId(u32 identifier);
void pp_seqVolume(u8 channel, u16 duration, u32 identifier, u8 flags);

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

void pp_seqVolume(u8 channel, u16 duration, u32 identifier, u8 flags)
{
    {
        u32 original;
        s32 i;
        original = identifier;
        identifier = pp_seqGetPrivateId(identifier);
        if (identifier != 4294967295u)
            {
                if (!(identifier & 2147483648u))
                    {
                        pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(channel), pp_ai(duration), pp_ai(pp_ld_u8(0x80043EB8u + identifier * 4088u + 4036 /*SequenceContext.channelFC4*/)), pp_ai(flags), pp_ai(original));
                        for (i = 0; i < 64; i++)
                            {
                                if (pp_ld_u8(0x80043EB8u + identifier * 4088u + 1320 /*SequenceContext.channels528*/ + (u32)i * 1u) != pp_ld_u8(0x80043EB8u + identifier * 4088u + 4036 /*SequenceContext.channelFC4*/))
                                    {
                                        pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(channel), pp_ai(duration), pp_ai(pp_ld_u8(0x80043EB8u + identifier * 4088u + 1320 /*SequenceContext.channels528*/ + (u32)i * 1u)), pp_ai(0), pp_ai(0));
                                    }
                            }
                    }
                else
                    {
                        identifier = identifier & 2147483647u;
                        switch (flags & 15)
                            {
                                case 0:
                                    pp_st_u8(0x80043EB8u + identifier * 4088u + 4064 /*SequenceContext.valueFE0*/, channel);
                                break;
                                case 1:
                                    pp_st_u32(0x80043EB8u + identifier * 4088u + 4080 /*SequenceContext.pendingFF0*/, 0);
                                break;
                                case 2:
                                    pp_st_u8(0x80043EB8u + identifier * 4088u + 4064 /*SequenceContext.valueFE0*/, channel);
                                pp_st_u8(0x80043EB8u + identifier * 4088u + 4078 /*SequenceContext.flagsFEE*/, (u8)(pp_ld_u8(0x80043EB8u + identifier * 4088u + 4078 /*SequenceContext.flagsFEE*/) | 8));
                                break;
                                case 3:
                                    pp_st_u8(0x80043EB8u + identifier * 4088u + 4064 /*SequenceContext.valueFE0*/, channel);
                                pp_st_u8(0x80043EB8u + identifier * 4088u + 4078 /*SequenceContext.flagsFEE*/, (u8)(pp_ld_u8(0x80043EB8u + identifier * 4088u + 4078 /*SequenceContext.flagsFEE*/) | 128));
                                break;
                            }
                    }
            }
    }
}

PPRet pp_thunk_seqVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqVolume((u8)a[0].v.i, (u16)a[1].v.i, a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_seqVolume = { "seqVolume", 0x80019194u, "iiii", 'v', 32, pp_thunk_seqVolume, 'g' };
