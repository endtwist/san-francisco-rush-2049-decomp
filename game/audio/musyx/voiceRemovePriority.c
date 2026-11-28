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
#include "native/array_bounds.h"


/* Takes the voice off the list of its priority level (voice_channel_head chain of voice_priority_links links); a level whose list
 * becomes empty leaves the sorted list of used levels (voice_group_list, voice_level_links). */
void voiceRemovePriority(VoiceState *state)
{
    VoicePriorityLink *link;
    VoiceLevelLink *group;
    link = &ARRAY_AT(voice_priority_links, state->identifier & 0xFF);
    if (link->active == 1) {
        if (link->previous != 255) {
            ARRAY_AT(voice_priority_links, link->previous).next = link->next;
        } else {
            ARRAY_AT(voice_channel_head, state->priority_level).voice_index = link->next;
        }
        if (link->next != 255) {
            ARRAY_AT(voice_priority_links, link->next).previous = link->previous;
        } else if (link->previous == 255) {
            group = &ARRAY_AT(voice_level_links, state->priority_level);
            if (group->previous != 0xFFFF) {
                ARRAY_AT(voice_level_links, group->previous).next = group->next;
            } else {
                voice_group_list.head = group->next;
            }
            if (group->next != 0xFFFF) {
                ARRAY_AT(voice_level_links, group->next).previous = group->previous;
            }
        }
        link->active = 0;
    }
}
