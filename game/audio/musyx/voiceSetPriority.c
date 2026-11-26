/*
 * voiceSetPriority — MusyX synth: puts a voice on a priority level's list.
 *
 * Takes it off its old level if it is on a different one, adds it at the
 * head of the list for the new level (priority_level records the level) and
 * inserts the level into the sorted list of used levels if it was not there.
 *
 * ROM: 0x8001EF8C (432 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


/* Puts the voice at the head of the list of priority level `channel` (voice_channel_head, voice_priority_links links) and, when the
 * level had no voice, inserts the level into the ascending list of used levels (voice_group_list, voice_level_links). */
void pp_voiceSetPriority(VoiceState *state, u8 channel)
{
    u8 index;
    VoicePriorityLink *link;
    u16 current;
    u16 previous;
    index = (u8)state->identifier;
    MX_CHECK(index, voice_priority_links);
    link = &voice_priority_links[index];
    if (link->active == 1) {
        if (channel == state->priority_level)
            return;
        pp_voiceRemovePriority(state);
    }
    link->active = 1;
    link->previous = 255;
    link->next = voice_channel_head[channel].voice_index;
    if (voice_channel_head[channel].voice_index != 255) {
        MX_CHECK(voice_channel_head[channel].voice_index, voice_priority_links);
        voice_priority_links[voice_channel_head[channel].voice_index].previous = index;
    } else {
        if (voice_group_list.head != 0xFFFF) {
            if (channel >= voice_group_list.head) {
                current = voice_group_list.head;
                previous = current;
                while (current != 0xFFFF && channel >= current) {
                    previous = current;
                    current = voice_level_links[current].next;
                }
                voice_level_links[previous].next = channel;
                voice_level_links[channel].next = current;
                voice_level_links[channel].previous = previous;
                if (current != 0xFFFF)
                    voice_level_links[current].previous = channel;
            } else {
                voice_level_links[channel].next = voice_group_list.head;
                voice_level_links[channel].previous = 0xFFFF;
                voice_level_links[voice_group_list.head].previous = channel;
                voice_group_list.head = channel;
            }
        } else {
            voice_level_links[channel].next = 0xFFFF;
            voice_level_links[channel].previous = 0xFFFF;
            voice_group_list.head = channel;
        }
    }
    voice_channel_head[channel].voice_index = index;
    state->priority_level = channel;
}
