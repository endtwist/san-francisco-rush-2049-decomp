/*
 * seqKillAllInstances — MusyX sequencer: stops all 8 sequence instances.
 *
 * Each instance's notes are killed, its note lists returned to the pool and
 * its slot marked free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80018D40 (236 bytes)  seqStop
 * ROM: 0x80018E6C (72 bytes)  seqKillAllInstances
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"

static void seqStop_local(u32 identifier);

static void seqStop_local(u32 identifier)
{
    identifier = mx_seq_private_id(identifier);
    if (identifier != 0xFFFFFFFFu) {
        if ((identifier & (1u << 31)) == 0) {
            if (ARRAY_AT(seq_contexts, identifier).playing && !ARRAY_AT(seq_contexts, identifier).stopped) {
                ARRAY_AT(seq_contexts, identifier).playing = 0;
                seq_notes_kill(&ARRAY_AT(seq_contexts, identifier));
                seq_notes_release(&ARRAY_AT(seq_contexts, identifier));
            }
            ARRAY_AT(seq_contexts, identifier).stopped = 1;
        } else {
            identifier = identifier & 0x7FFFFFFFu;
            MX_CHECK(identifier, seq_contexts);
            if (ARRAY_AT(seq_contexts, identifier).playing && !ARRAY_AT(seq_contexts, identifier).stopped) {
                ARRAY_AT(seq_contexts, identifier).request_result = 0;
            }
        }
    }
}

void seqKillAllInstances(void)
{
    s32 i;
    for (i = 0; i < MX_COUNT(seq_contexts); i++) {
        seqStop_local(seq_contexts[i].identifier);
    }
}
