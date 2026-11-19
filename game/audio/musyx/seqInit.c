/*
 * seqInit — MusyX sequencer: initialises the sequencer.
 *
 * Marks all 8 instances as stopped and free, links the 256 24-byte note
 * nodes at 0x800426B0 into the free note pool (head 0x80043EB0) and zeroes
 * the public id counter (0x8004BE84).
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x800171C0 (220 bytes)  seq_note_pool_init
 * ROM: 0x800175A8 (12 bytes)  seq_id_counter_reset
 * ROM: 0x800199F4 (108 bytes)  seqInit
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

static void pp_seq_note_pool_init(void);
static void pp_seq_id_counter_reset(void);
void pp_seqInit(void);

/* the note pool: 256 nodes chained in index order, the first one the head of the free list */
static void pp_seq_note_pool_init(void)
{
    SequenceNode *previous;
    s32 i;
    previous = NULL;
    seq_80043EB0.note_free_list = &seq_nodes[0];
    for (i = 0; i < MX_COUNT(seq_nodes); i++) {
        seq_nodes[i].previous = previous;
        if (previous != NULL) {
            previous->next = &seq_nodes[i];
        }
        previous = &seq_nodes[i];
    }
    previous->next = NULL;
}

static void pp_seq_id_counter_reset(void)
{
    seq.public_id_counter = 0;
}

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

PPRet pp_thunk_seqInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqInit();
    return r;
}
const PPPortInfo pp_info_seqInit = { "seqInit", 0x800199F4u, "", 'v', 32, pp_thunk_seqInit, 'g' };
