/*
 * vidRemoveVoiceReferences — MusyX synth: detaches a voice from its public
 * id chain.
 *
 * Clears the voice's last-started entry, then relinks the chain around it: a
 * voice in the middle just unlinks; the head of a chain with a successor
 * passes the id node to the successor; the only voice of a chain returns its
 * id node to the free list.
 *
 * ROM: 0x8001EB10 (464 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_vidRemoveVoiceReferences(u32 state);

void pp_vidRemoveVoiceReferences(u32 state)
{
    {
        voiceResetLastStarted(state);
        if (pp_ld_u32(state + 96 /*VoiceState.identifier60*/) != 4294967295u)
            {
                if (pp_ld_u32(state + 20 /*VoiceState.parent_identifier*/) != 4294967295u)
                    {
                        ST(arr_8004BEB8, pp_ld_u32(state + 20 /*VoiceState.parent_identifier*/) & 255, next_identifier, pp_ld_u32(state + 16 /*VoiceState.next_identifier*/));
                        if (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) != 4294967295u)
                            {
                                ST(arr_8004BEB8, pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) & 255, parent_identifier, pp_ld_u32(state + 20 /*VoiceState.parent_identifier*/));
                            }
                    }
                else
                    if (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) != 4294967295u)
                        {
                            pp_st_s32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 12 /*SequenceNode.value*/, (s32)pp_ld_u32(state + 16 /*VoiceState.next_identifier*/));
                            ST(arr_8004BEB8, pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) & 255, parent_identifier, 4294967295u);
                            ST(arr_8004BEB8, pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) & 255, entry18, pp_ld_u32(state + 24 /*VoiceState.entry18*/));
                        }
                    else
                        {
                            if (pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/) != 0)
                                {
                                    pp_st_u32(pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/) + 0 /*SequenceNode.next*/, pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/));
                                }
                            else
                                {
                                    ST(vid_list.head, pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/));
                                }
                            if (pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/) != 0)
                                {
                                    pp_st_u32(pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/) + 4 /*SequenceNode.previous*/, pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/));
                                }
                            pp_st_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/, LD(vid_list.free_nodes));
                            if (LD(vid_list.free_nodes) != 0)
                                pp_st_u32(LD(vid_list.free_nodes) + 4 /*SequenceNode.previous*/, pp_ld_u32(state + 24 /*VoiceState.entry18*/));
                            pp_st_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/, 0);
                            ST(vid_list.free_nodes, pp_ld_u32(state + 24 /*VoiceState.entry18*/));
                        }
            }
    }
}

PPRet pp_thunk_vidRemoveVoiceReferences(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vidRemoveVoiceReferences(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vidRemoveVoiceReferences = { "vidRemoveVoiceReferences", 0x8001EB10u, "i", 'v', 32, pp_thunk_vidRemoveVoiceReferences, 'g' };
