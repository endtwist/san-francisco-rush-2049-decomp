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

static void seqStop_local(u32 identifier);

static void seqStop_local(u32 identifier)
{
    identifier = mx_seq_private_id(identifier);
    if (identifier != 4294967295u) {
        if ((identifier & 2147483648u) == 0) {
            MX_CHECK(identifier, seq_contexts);
            if (seq_contexts[identifier].activeFC0 && !seq_contexts[identifier].inactiveFC1) {
                seq_contexts[identifier].activeFC0 = 0;
                pp_seq_notes_kill(&seq_contexts[identifier]);
                pp_seq_notes_release(&seq_contexts[identifier]);
            }
            seq_contexts[identifier].inactiveFC1 = 1;
        } else {
            identifier = identifier & 2147483647u;
            MX_CHECK(identifier, seq_contexts);
            if (seq_contexts[identifier].activeFC0 && !seq_contexts[identifier].inactiveFC1) {
                seq_contexts[identifier].request_result = 0;
            }
        }
    }
}

void pp_seqKillAllInstances(void)
{
    s32 i;
    for (i = 0; i < MX_COUNT(seq_contexts); i++) {
        seqStop_local(seq_contexts[i].identifier);
    }
}
