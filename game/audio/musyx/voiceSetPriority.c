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
#include "state.h"
#include "rom_calls.h"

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
                voiceRemovePriority(state);
            }
        pp_st_u16(link + 2 /*ChannelLink.active*/, 1);
        pp_st_u8(link + 0 /*ChannelLink.previous*/, 255);
        pp_st_u8(link + 1 /*ChannelLink.next*/, LD(voice_channel_head, channel, voice_index));
        if (LD(voice_channel_head, channel, voice_index) != 255)
            {
                ST(arr_800504C8, LD(voice_channel_head, channel, voice_index), previous, index);
            }
        else
            {
                if (LD(voice_group_list.head) != 65535)
                    {
                        if (channel >= LD(voice_group_list.head))
                            {
                                current = LD(voice_group_list.head);
                                while (current != 65535 && channel >= current)
                                    {
                                        previous = current;
                                        current = LD(arr_80050648, current, next);
                                    }
                                ST(arr_80050648, previous, next, channel);
                                ST(arr_80050648, channel, next, current);
                                ST(arr_80050648, channel, previous, previous);
                                if (current != 65535)
                                    ST(arr_80050648, current, previous, channel);
                            }
                        else
                            {
                                ST(arr_80050648, channel, next, LD(voice_group_list.head));
                                ST(arr_80050648, channel, previous, 65535);
                                ST(arr_80050648, LD(voice_group_list.head), previous, channel);
                                ST(voice_group_list.head, channel);
                            }
                    }
                else
                    {
                        ST(arr_80050648, channel, next, 65535);
                        ST(arr_80050648, channel, previous, 65535);
                        ST(voice_group_list.head, channel);
                    }
            }
        ST(voice_channel_head, channel, voice_index, index);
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
