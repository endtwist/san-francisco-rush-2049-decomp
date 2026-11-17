/*
 * seq_note_keyoffs_handle — MusyX sequencer: ends notes whose length has run
 * out.
 *
 * For each note on the current sequence's active list, if its time plus half
 * a tick step has reached its deadline the voice is keyed off
 * (synthSendKeyOff) and the note moves to the key-off list; otherwise the
 * note's own time advances by one tick step. Returns 0 if there were no
 * active notes, else 1.
 *
 * ROM: 0x80018184 (200 bytes)
 */
#include "pp_rt.h"

s32 pp_seq_note_keyoffs_handle(void);

s32 pp_seq_note_keyoffs_handle(void)
{
    {
        u32 node;
        u32 next;
        s32 sum;
        if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3960 /*Context.headF78*/) == 0)
            return 0;
        node = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3960 /*Context.headF78*/);
        while (node != 0)
            {
                next = pp_ld_u32(node + 0 /*TimedNode.next*/);
                sum = (s32)((u32)pp_ld_s32(node + 20 /*TimedNode.whole*/) + (u32)pp_ld_s32(pp_ld_u32(0x8004BE80u) + 288 /*Context.half120*/));
                if (sum >= pp_ld_s32(node + 12 /*TimedNode.deadline*/))
                    {
                        (s32)pp_call_i(0x8001B8C4u, "i", "synthSendKeyOff", 1, pp_ai(pp_ld_u32(node + 8 /*TimedNode.identifier*/)));
                        pp_call_v(0x800174D0u, "i", "seq_note_to_keyoff", 1, pp_ai(node));
                    }
                else
                    {
                        sum = (s32)(pp_ld_u32(node + 16 /*TimedNode.fraction*/) + pp_ld_u32(pp_ld_u32(0x8004BE80u) + 280 /*Context.fraction118*/));
                        pp_st_u32(node + 16 /*TimedNode.fraction*/, (u32)sum & 65535);
                        sum = sum >> 16;
                        pp_st_s32(node + 20 /*TimedNode.whole*/, (s32)((u32)pp_ld_s32(node + 20 /*TimedNode.whole*/) + (u32)sum + (u32)pp_ld_s32(pp_ld_u32(0x8004BE80u) + 284 /*Context.whole11C*/)));
                    }
                node = next;
            }
        return 1;
    }
}

PPRet pp_thunk_seq_note_keyoffs_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_seq_note_keyoffs_handle();
    return r;
}
const PPPortInfo pp_info_seq_note_keyoffs_handle = { "seq_note_keyoffs_handle", 0x80018184u, "", 'i', 32, pp_thunk_seq_note_keyoffs_handle, 'g' };
