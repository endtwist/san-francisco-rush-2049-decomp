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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_seq_note_to_keyoff(SequenceNode *node);
s32 pp_synthSendKeyOff(u32 key);

s32 pp_seq_note_keyoffs_handle(void);

s32 pp_seq_note_keyoffs_handle(void)
{
    SequenceContext *context = seq.current_context;
    SequenceNode *node;
    SequenceNode *next;
    s32 sum;
    if (context->note_head == NULL)
        return 0;
    node = context->note_head;
    while (node != NULL) {
        next = node->next;
        sum = (s32)((u32)node->whole + (u32)context->half120);
        if (sum >= node->deadline) {
            pp_synthSendKeyOff(node->identifier);
            pp_seq_note_to_keyoff(node);
        } else {
            sum = (s32)(node->fraction + context->fraction118);
            node->fraction = (u32)sum & 65535;
            sum = sum >> 16;
            node->whole = (s32)((u32)node->whole + (u32)sum + (u32)context->whole11C);
        }
        node = next;
    }
    return 1;
}

PPRet pp_thunk_seq_note_keyoffs_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_seq_note_keyoffs_handle();
    return r;
}
const PPPortInfo pp_info_seq_note_keyoffs_handle = { "seq_note_keyoffs_handle", 0x80018184u, "", 'i', 32, pp_thunk_seq_note_keyoffs_handle, 'g' };
