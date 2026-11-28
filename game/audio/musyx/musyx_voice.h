/*
 * musyx_voice.h -- the voice-id chain unlink shared by vidRemoveVoiceReferences, voiceKill and voiceKillSound (included after
 * native/types.h, native/layout.h, musyx_native.h and rom_calls.h). The ROM has the routine once and the decompiled files carry
 * local copies; here the three native files share one.
 */
#ifndef MUSYX_VOICE_H
#define MUSYX_VOICE_H

void voiceResetLastStarted(VoiceState *voice);

/* Detaches a voice from its public id chain. The chain links voices by id (low byte: the voice index); the
 * first voice of a chain owns the id node (id_node) of the sorted used list. A voice in the middle just unlinks; the head of a
 * chain with a successor hands the node to the successor; the only voice of a chain returns the node to the free list. A voice index (the id's
 * low byte) past the voice table names what the original's address names there (ARRAY_AT). */
static inline void mx_vid_remove_voice_references(VoiceState *state)
{
    VidNode *node;
    voiceResetLastStarted(state);
    if (state->identifier != 0xFFFFFFFFu) {
        if (state->parent_identifier != 0xFFFFFFFFu) {
            ARRAY_AT(synth_voice_table, state->parent_identifier & 0xFF).next_identifier = state->next_identifier;
            if (state->next_identifier != 0xFFFFFFFFu)
                ARRAY_AT(synth_voice_table, state->next_identifier & 0xFF).parent_identifier = state->parent_identifier;
        } else if (state->next_identifier != 0xFFFFFFFFu) {
            state->id_node->value = (s32)state->next_identifier;
            ARRAY_AT(synth_voice_table, state->next_identifier & 0xFF).parent_identifier = 0xFFFFFFFFu;
            ARRAY_AT(synth_voice_table, state->next_identifier & 0xFF).id_node = state->id_node;
        } else {
            node = state->id_node;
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
