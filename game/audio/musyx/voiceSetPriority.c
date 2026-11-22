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
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_voiceRemovePriority(VoiceState *state);

void pp_voiceSetPriority(VoiceState *state, u8 channel);

/* Puts the voice at the head of the list of priority level `channel` (voice_channel_head, arr_800504C8 links) and, when the
 * level had no voice, inserts the level into the ascending list of used levels (voice_group_list, arr_80050648). */
void pp_voiceSetPriority(VoiceState *state, u8 channel)
{
    u8 index;
    arr_800504C8_t *link;
    u16 current;
    u16 previous;
    index = (u8)state->identifier;
    MX_CHECK(index, arr_800504C8);
    link = &arr_800504C8[index];
    if (link->active == 1) {
        if (channel == state->channel2E)
            return;
        pp_voiceRemovePriority(state);
    }
    link->active = 1;
    link->previous = 255;
    link->next = voice_channel_head[channel].voice_index;
    if (voice_channel_head[channel].voice_index != 255) {
        MX_CHECK(voice_channel_head[channel].voice_index, arr_800504C8);
        arr_800504C8[voice_channel_head[channel].voice_index].previous = index;
    } else {
        if (voice_group_list.head != 65535) {
            if (channel >= voice_group_list.head) {
                current = voice_group_list.head;
                previous = current;
                while (current != 65535 && channel >= current) {
                    previous = current;
                    current = arr_80050648[current].next;
                }
                arr_80050648[previous].next = channel;
                arr_80050648[channel].next = current;
                arr_80050648[channel].previous = previous;
                if (current != 65535)
                    arr_80050648[current].previous = channel;
            } else {
                arr_80050648[channel].next = voice_group_list.head;
                arr_80050648[channel].previous = 65535;
                arr_80050648[voice_group_list.head].previous = channel;
                voice_group_list.head = channel;
            }
        } else {
            arr_80050648[channel].next = 65535;
            arr_80050648[channel].previous = 65535;
            voice_group_list.head = channel;
        }
    }
    voice_channel_head[channel].voice_index = index;
    state->channel2E = channel;
}

PPRet pp_thunk_voiceSetPriority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceSetPriority((VoiceState *)nat_ptr(a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_voiceSetPriority = { "voiceSetPriority", 0x8001EF8Cu, "ii", 'v', 32, pp_thunk_voiceSetPriority, 'g' };
