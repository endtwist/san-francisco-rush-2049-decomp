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
#include "state.h"

static void pp_seq_note_pool_init(void);
static void pp_seq_id_counter_reset(void);
void pp_seqInit(void);

static void pp_seq_note_pool_init(void)
{
    {
        u32 previous;
        s32 i;
        previous = 0;
        ST(st_seq.note_free_list, 0x800426B0u);
        for (i = 0; i < 256; i++)
            {
                ST(arr_800426B0, i, previous, previous);
                if (previous != 0)
                    {
                        pp_st_u32(previous + 0 /*SequenceNode.next*/, 0x800426B0u + (u32)i * 24u);
                    }
                previous = 0x800426B0u + (u32)i * 24u;
            }
        pp_st_u32(previous + 0 /*SequenceNode.next*/, 0);
    }
}

static void pp_seq_id_counter_reset(void)
{
    {
        ST(st_seq.public_id_counter, 0);
    }
}

void pp_seqInit(void)
{
    {
        u32 index;
        for (index = 0; index < 8; index++)
            {
                ST(arr_80043EB8, index, activeFC0, 0);
                ST(arr_80043EB8, index, inactiveFC1, 1);
            }
        pp_seq_note_pool_init();
        pp_seq_id_counter_reset();
    }
}

PPRet pp_thunk_seqInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqInit();
    return r;
}
const PPPortInfo pp_info_seqInit = { "seqInit", 0x800199F4u, "", 'v', 32, pp_thunk_seqInit, 'g' };
