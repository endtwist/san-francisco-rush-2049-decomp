/*
 * seq_tempo_track_handle — MusyX sequencer: applies the tempo changes of the
 * master track that are due.
 *
 * Each 8-byte entry is a time and a tempo; while the next entry's time has
 * been reached, synthSetBpm is called with its tempo and it becomes the
 * current rate.
 *
 * ROM: 0x80018A30 (188 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_seq_tempo_track_handle(void)
{
    SequenceContext *context = seq.current_context;
    if (context->tempo_track) {
        while (mxr_be32((const u8 *)context->tempo_track_cursor) != 0xFFFFFFFFu) {
            if (context->master_time + context->tick_half < mxr_be32((const u8 *)context->tempo_track_cursor))
                break;
            context->bpm = mxr_be32((const u8 *)context->tempo_track_cursor + 4);
            pp_synthSetBpm(context->bpm, (u8)seq.current_index);
            context->tempo_track_cursor = (u8 *)context->tempo_track_cursor + 8;
        }
    }
}
