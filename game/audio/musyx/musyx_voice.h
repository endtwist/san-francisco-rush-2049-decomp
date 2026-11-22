/*
 * musyx_voice.h -- the voice-id chain unlink shared by vidRemoveVoiceReferences, voiceKill and voiceKillSound (included after
 * native/types.h, native/nat.h, musyx_native.h and rom_calls.h). The ROM has the routine once and the decompiled files carry
 * local copies; here the three native files share one.
 */
#ifndef MUSYX_VOICE_H
#define MUSYX_VOICE_H

void pp_voiceResetLastStarted(VoiceState *voice);

/* Detaches a voice from its public id chain (ROM 0x8001EB10). The chain links voices by id (low byte: the voice index); the
 * first voice of a chain owns the id node (entry18) of the sorted used list. A voice in the middle just unlinks; the head of a
 * chain with a successor hands the node to the successor; the only voice of a chain returns the node to the free list. */
static inline void mx_vid_remove_voice_references(VoiceState *state)
{
    VidNode *node;
    pp_voiceResetLastStarted(state);
    if (state->identifier != 4294967295u) {
        if (state->parent_identifier != 4294967295u) {
            MX_CHECK(state->parent_identifier & 255, synth_voice_table);
            synth_voice_table[state->parent_identifier & 255].next_identifier = state->next_identifier;
            if (state->next_identifier != 4294967295u) {
                MX_CHECK(state->next_identifier & 255, synth_voice_table);
                synth_voice_table[state->next_identifier & 255].parent_identifier = state->parent_identifier;
            }
        } else if (state->next_identifier != 4294967295u) {
            MX_CHECK(state->next_identifier & 255, synth_voice_table);
            state->entry18->value = (s32)state->next_identifier;
            synth_voice_table[state->next_identifier & 255].parent_identifier = 4294967295u;
            synth_voice_table[state->next_identifier & 255].entry18 = state->entry18;
        } else {
            node = state->entry18;
            if (node->previous != NULL)
                node->previous->next = node->next;
            else
                vid_list.head = node->next;
            if (node->next != NULL)
                node->next->previous = node->previous;
            node->next = vid_list.free_nodes;
            if (vid_list.free_nodes != NULL)
                vid_list.free_nodes->previous = node;
            node->previous = NULL;
            vid_list.free_nodes = node;
        }
    }
}

#endif
