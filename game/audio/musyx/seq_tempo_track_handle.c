/*
 * seq_tempo_track_handle — MusyX sequencer: applies the tempo changes of the
 * master track that are due.
 *
 * Each 8-byte entry is a time and a tempo; while the next entry's time has
 * been reached, synthSetBpm() is called with its tempo and it becomes the
 * current rate.
 *
 * ROM: 0x80018A30 (188 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_synthSetBpm(u32 value, u8 index);

void pp_seq_tempo_track_handle(void);

void pp_seq_tempo_track_handle(void)
{
    SequenceContext *context = seq.current_context;
    if (context->timingStartF68) {
        while (mxr_be32((const u8 *)context->currentF6C) != 4294967295u) {
            if (context->highF74 + context->half120 < mxr_be32((const u8 *)context->currentF6C))
                break;
            context->rate124 = mxr_be32((const u8 *)context->currentF6C + 4);
            pp_synthSetBpm(context->rate124, (u8)seq.current_index);
            context->currentF6C = (const u8 *)context->currentF6C + 8;
        }
    }
}

PPRet pp_thunk_seq_tempo_track_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    if (seq.current_context != NULL && seq.current_context->currentF6C != NULL)
        mxr_fix(&seq.current_context->currentF6C);   /* the pair list is song data: a window of the image */
    pp_seq_tempo_track_handle();
    return r;
}
const PPPortInfo pp_info_seq_tempo_track_handle = { "seq_tempo_track_handle", 0x80018A30u, "", 'v', 32, pp_thunk_seq_tempo_track_handle, 'g' };
