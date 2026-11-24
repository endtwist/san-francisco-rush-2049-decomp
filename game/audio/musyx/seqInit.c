/*
 * seqInit — MusyX sequencer: initialises the sequencer.
 *
 * Marks all 8 instances as stopped and free, links the 256 note nodes of
 * seq_nodes into the free note pool (seq_free_notes.note_free_list) and zeroes
 * the public id counter (seq.public_id_counter).
 *
 * ROM: 0x800199F4 (108 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_seqInit(void)
{
    u32 index;
    for (index = 0; index < (u32)MX_COUNT(seq_contexts); index++) {
        seq_contexts[index].activeFC0 = 0;
        seq_contexts[index].inactiveFC1 = 1;
    }
    pp_seq_note_pool_init();
    pp_seq_id_counter_reset();
}
