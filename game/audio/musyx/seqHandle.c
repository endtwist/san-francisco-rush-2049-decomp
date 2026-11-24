/*
 * seqHandle — MusyX sequencer: per-tick update of all playing sequences.
 *
 * Does nothing until the engine is configured (synth.frame_samples non-zero). For
 * each of the 8 instances with its play flag set it makes that instance
 * current (context pointer seq.current_context, index seq.current_index, fade-out state
 * seq.current_fade_out_active) and runs one step: tempo track, tick rate, master time,
 * pattern list, track events, pitch bend and modulation streams, track time
 * and note key-offs, then frees the notes whose voices have ended. An
 * instance whose pattern list, track events and key-offs all report nothing
 * left is marked finished and free.
 *
 * ROM: 0x800198C8 (300 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_seqHandle(void)
{
    s32 i;
    u8 first;
    u8 second;
    u8 third;
    if (synth.frame_samples) {
        for (i = 0; i < MX_COUNT(seq_contexts); i++) {
            if (seq_contexts[i].activeFC0) {
                seq.current_context = &seq_contexts[i];
                seq.current_index = (u32)i;
                seq.current_fade_out_active = (u8)pp_synthIsFadeOutActive(seq_contexts[i].channelFC4);
                pp_seq_tempo_track_handle();
                pp_seq_tick_rate_update();
                pp_seq_master_time_advance();
                first = (u8)pp_seq_pattern_list_handle();
                second = (u8)pp_seq_track_events_handle();
                pp_seq_pitchbend_stream_handle();
                pp_seq_modwheel_stream_handle();
                pp_seq_track_time_advance();
                third = (u8)pp_seq_note_keyoffs_handle();
                pp_seq_keyoff_notes_reap();
                if (!first && !second && !third) {
                    seq_contexts[i].activeFC0 = 0;
                    seq_contexts[i].inactiveFC1 = 1;
                }
            }
        }
    }
}
