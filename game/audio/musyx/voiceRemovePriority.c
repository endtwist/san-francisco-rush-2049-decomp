/*
 * voiceRemovePriority — MusyX synth: removes a voice from its priority
 * level's list, and the level from the list of used levels when it becomes
 * empty.
 *
 * ROM: 0x8001EE9C (240 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


/* Takes the voice off the list of its priority level (voice_channel_head chain of voice_priority_links links); a level whose list
 * becomes empty leaves the sorted list of used levels (voice_group_list, voice_level_links). */
void pp_voiceRemovePriority(VoiceState *state)
{
    VoicePriorityLink *link;
    VoiceLevelLink *group;
    MX_CHECK(state->identifier & 0xFF, voice_priority_links);
    link = &voice_priority_links[state->identifier & 0xFF];
    if (link->active == 1) {
        if (link->previous != 255) {
            MX_CHECK(link->previous, voice_priority_links);
            voice_priority_links[link->previous].next = link->next;
        } else {
            MX_CHECK(state->priority_level, voice_channel_head);
            voice_channel_head[state->priority_level].voice_index = link->next;
        }
        if (link->next != 255) {
            MX_CHECK(link->next, voice_priority_links);
            voice_priority_links[link->next].previous = link->previous;
        } else if (link->previous == 255) {
            MX_CHECK(state->priority_level, voice_level_links);
            group = &voice_level_links[state->priority_level];
            if (group->previous != 0xFFFF) {
                MX_CHECK(group->previous, voice_level_links);
                voice_level_links[group->previous].next = group->next;
            } else {
                voice_group_list.head = group->next;
            }
            if (group->next != 0xFFFF) {
                MX_CHECK(group->next, voice_level_links);
                voice_level_links[group->next].previous = group->previous;
            }
        }
        link->active = 0;
    }
}
