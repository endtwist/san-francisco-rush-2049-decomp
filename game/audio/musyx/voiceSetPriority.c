/*
 * voiceSetPriority — MusyX synth: puts a voice on a priority level's list.
 *
 * Takes it off its old level if it is on a different one, adds it at the
 * head of the list for the new level (offset 0x2E records the level) and
 * inserts the level into the sorted list of used levels if it was not there.
 *
 * ROM: 0x8001EF8C (432 bytes)
 */
#include "pp_rt.h"

void pp_voiceSetPriority(u32 state, u8 channel);

void pp_voiceSetPriority(u32 state, u8 channel)
{
    {
        u8 index;
        u32 link;
        u16 current;
        u16 previous;
        index = (u8)pp_ld_u32(state + 96 /*VoicePrefix.identifier60*/);
        link = 0x800504C8u + index * 4u;
        if (pp_ld_u16(link + 2 /*ChannelLink.active*/) == 1)
            {
                if (channel == pp_ld_u8(state + 46 /*VoicePrefix.channel2E*/))
                    return;
                pp_call_v(0x8001EE9Cu, "i", "voiceRemovePriority", 1, pp_ai(state));
            }
        pp_st_u16(link + 2 /*ChannelLink.active*/, 1);
        pp_st_u8(link + 0 /*ChannelLink.previous*/, 255);
        pp_st_u8(link + 1 /*ChannelLink.next*/, pp_ld_u8(0x80050548u + channel * 1u));
        if (pp_ld_u8(0x80050548u + channel * 1u) != 255)
            {
                pp_st_u8(0x800504C8u + pp_ld_u8(0x80050548u + channel * 1u) * 4u + 0 /*ChannelLink.previous*/, index);
            }
        else
            {
                if (pp_ld_u16(0x80050A48u) != 65535)
                    {
                        if (channel >= pp_ld_u16(0x80050A48u))
                            {
                                current = pp_ld_u16(0x80050A48u);
                                while (current != 65535 && channel >= current)
                                    {
                                        previous = current;
                                        current = pp_ld_u16(0x80050648u + current * 4u + 0 /*GroupLink.next*/);
                                    }
                                pp_st_u16(0x80050648u + previous * 4u + 0 /*GroupLink.next*/, channel);
                                pp_st_u16(0x80050648u + channel * 4u + 0 /*GroupLink.next*/, current);
                                pp_st_u16(0x80050648u + channel * 4u + 2 /*GroupLink.previous*/, previous);
                                if (current != 65535)
                                    pp_st_u16(0x80050648u + current * 4u + 2 /*GroupLink.previous*/, channel);
                            }
                        else
                            {
                                pp_st_u16(0x80050648u + channel * 4u + 0 /*GroupLink.next*/, pp_ld_u16(0x80050A48u));
                                pp_st_u16(0x80050648u + channel * 4u + 2 /*GroupLink.previous*/, 65535);
                                pp_st_u16(0x80050648u + pp_ld_u16(0x80050A48u) * 4u + 2 /*GroupLink.previous*/, channel);
                                pp_st_u16(0x80050A48u, channel);
                            }
                    }
                else
                    {
                        pp_st_u16(0x80050648u + channel * 4u + 0 /*GroupLink.next*/, 65535);
                        pp_st_u16(0x80050648u + channel * 4u + 2 /*GroupLink.previous*/, 65535);
                        pp_st_u16(0x80050A48u, channel);
                    }
            }
        pp_st_u8(0x80050548u + channel * 1u, index);
        pp_st_u8(state + 46 /*VoicePrefix.channel2E*/, channel);
    }
}

PPRet pp_thunk_voiceSetPriority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceSetPriority(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_voiceSetPriority = { "voiceSetPriority", 0x8001EF8Cu, "ii", 'v', 32, pp_thunk_voiceSetPriority, 'g' };
