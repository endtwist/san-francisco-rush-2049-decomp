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

/* Takes the voice off the list of its priority level (voice_channel_head chain of voice_priority_links links); a level whose list
 * becomes empty leaves the sorted list of used levels (voice_group_list, voice_level_links). */
void pp_voiceRemovePriority(VoiceState *state)
{
    VoicePriorityLink *link;
    VoiceLevelLink *group;
    MX_CHECK(state->identifier & 255, voice_priority_links);
    link = &voice_priority_links[state->identifier & 255];
    if (link->active == 1) {
        if (link->previous != 255) {
            MX_CHECK(link->previous, voice_priority_links);
            voice_priority_links[link->previous].next = link->next;
        } else {
            voice_channel_head[state->channel2E].voice_index = link->next;
        }
        if (link->next != 255) {
            MX_CHECK(link->next, voice_priority_links);
            voice_priority_links[link->next].previous = link->previous;
        } else if (link->previous == 255) {
            group = &voice_level_links[state->channel2E];
            if (group->previous != 65535)
                voice_level_links[group->previous].next = group->next;
            else
                voice_group_list.head = group->next;
            if (group->next != 65535)
                voice_level_links[group->next].previous = group->previous;
        }
        link->active = 0;
    }
}
