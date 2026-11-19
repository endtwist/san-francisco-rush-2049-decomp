/*
 * voiceRemovePriority — MusyX synth: removes a voice from its priority
 * level's list, and the level from the list of used levels when it becomes
 * empty.
 *
 * ROM: 0x8001EE9C (240 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_voiceRemovePriority(VoiceState *state);

/* Takes the voice off the list of its priority level (voice_channel_head chain of arr_800504C8 links); a level whose list
 * becomes empty leaves the sorted list of used levels (voice_group_list, arr_80050648). */
void pp_voiceRemovePriority(VoiceState *state)
{
    arr_800504C8_t *link;
    arr_80050648_t *group;
    MX_CHECK(state->identifier & 255, arr_800504C8);
    link = &arr_800504C8[state->identifier & 255];
    if (link->active == 1) {
        if (link->previous != 255) {
            MX_CHECK(link->previous, arr_800504C8);
            arr_800504C8[link->previous].next = link->next;
        } else {
            voice_channel_head[state->channel2E].voice_index = link->next;
        }
        if (link->next != 255) {
            MX_CHECK(link->next, arr_800504C8);
            arr_800504C8[link->next].previous = link->previous;
        } else if (link->previous == 255) {
            group = &arr_80050648[state->channel2E];
            if (group->previous != 65535)
                arr_80050648[group->previous].next = group->next;
            else
                voice_group_list.head = group->next;
            if (group->next != 65535)
                arr_80050648[group->next].previous = group->previous;
        }
        link->active = 0;
    }
}

PPRet pp_thunk_voiceRemovePriority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceRemovePriority((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voiceRemovePriority = { "voiceRemovePriority", 0x8001EE9Cu, "i", 'v', 32, pp_thunk_voiceRemovePriority, 'g' };
