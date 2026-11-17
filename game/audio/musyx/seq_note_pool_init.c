/*
 * seq_note_pool_init — MusyX sequencer: links the 256 24-byte note nodes at
 * 0x800426B0 into the free pool (head 0x80043EB0).
 *
 * ROM: 0x800171C0 (220 bytes)
 */
#include "pp_rt.h"

void pp_seq_note_pool_init(void);

void pp_seq_note_pool_init(void)
{
    {
        u32 previous;
        s32 i;
        previous = 0;
        pp_st_u32(0x80043EB0u, 0x800426B0u);
        for (i = 0; i < 256; i++)
            {
                pp_st_u32(0x800426B0u + (u32)i * 24u + 4 /*SequenceNode.previous*/, previous);
                if (previous != 0)
                    {
                        pp_st_u32(previous + 0 /*SequenceNode.next*/, 0x800426B0u + (u32)i * 24u);
                    }
                previous = 0x800426B0u + (u32)i * 24u;
            }
        pp_st_u32(previous + 0 /*SequenceNode.next*/, 0);
    }
}

PPRet pp_thunk_seq_note_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_note_pool_init();
    return r;
}
const PPPortInfo pp_info_seq_note_pool_init = { "seq_note_pool_init", 0x800171C0u, "", 'v', 32, pp_thunk_seq_note_pool_init, 'g' };
