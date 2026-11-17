/*
 * voiceRemovePriority — MusyX synth: removes a voice from its priority
 * level's list, and the level from the list of used levels when it becomes
 * empty.
 *
 * ROM: 0x8001EE9C (240 bytes)
 */
#include "pp_rt.h"

void pp_voiceRemovePriority(u32 state);

void pp_voiceRemovePriority(u32 state)
{
    {
        u32 link;
        u32 group;
        link = 0x800504C8u + (pp_ld_u32(state + 96 /*VoicePrefix_8001EE9C.identifier60*/) & 255) * 4u;
        if (pp_ld_u16(link + 2 /*ChannelLink_8001EE9C.active*/) == 1)
            {
                if (pp_ld_u8(link + 0 /*ChannelLink_8001EE9C.previous*/) != 255)
                    pp_st_u8(0x800504C8u + pp_ld_u8(link + 0 /*ChannelLink_8001EE9C.previous*/) * 4u + 1 /*ChannelLink_8001EE9C.next*/, pp_ld_u8(link + 1 /*ChannelLink_8001EE9C.next*/));
                else
                    pp_st_u8(0x80050548u + pp_ld_u8(state + 46 /*VoicePrefix_8001EE9C.channel2E*/) * 1u, pp_ld_u8(link + 1 /*ChannelLink_8001EE9C.next*/));
                if (pp_ld_u8(link + 1 /*ChannelLink_8001EE9C.next*/) != 255)
                    pp_st_u8(0x800504C8u + pp_ld_u8(link + 1 /*ChannelLink_8001EE9C.next*/) * 4u + 0 /*ChannelLink_8001EE9C.previous*/, pp_ld_u8(link + 0 /*ChannelLink_8001EE9C.previous*/));
                else
                    if (pp_ld_u8(link + 0 /*ChannelLink_8001EE9C.previous*/) == 255)
                        {
                            group = 0x80050648u + pp_ld_u8(state + 46 /*VoicePrefix_8001EE9C.channel2E*/) * 4u;
                            if (pp_ld_u16(group + 2 /*GroupLink_8001EE9C.previous*/) != 65535)
                                pp_st_u16(0x80050648u + pp_ld_u16(group + 2 /*GroupLink_8001EE9C.previous*/) * 4u + 0 /*GroupLink_8001EE9C.next*/, pp_ld_u16(group + 0 /*GroupLink_8001EE9C.next*/));
                            else
                                pp_st_u16(0x80050A48u, pp_ld_u16(group + 0 /*GroupLink_8001EE9C.next*/));
                            if (pp_ld_u16(group + 0 /*GroupLink_8001EE9C.next*/) != 65535)
                                pp_st_u16(0x80050648u + pp_ld_u16(group + 0 /*GroupLink_8001EE9C.next*/) * 4u + 2 /*GroupLink_8001EE9C.previous*/, pp_ld_u16(group + 2 /*GroupLink_8001EE9C.previous*/));
                        }
                pp_st_u16(link + 2 /*ChannelLink_8001EE9C.active*/, 0);
            }
    }
}

PPRet pp_thunk_voiceRemovePriority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceRemovePriority(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceRemovePriority = { "voiceRemovePriority", 0x8001EE9Cu, "i", 'v', 32, pp_thunk_voiceRemovePriority, 'g' };
