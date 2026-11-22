/*
 * seq_pitchbend_stream_handle — MusyX sequencer: plays the pitch wheel
 * streams of the current sequence.
 *
 * Same stream format as pp_seq_modwheel_stream_handle(): each due event adds a
 * signed change to the track's 14-bit wheel value, which is written to
 * controllers 128 (high 7 bits) and 129 (low 7 bits) of the track's channel.
 *
 * ROM: 0x8001824C (508 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_seq_modwheel_stream_handle(void);
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

void pp_seq_pitchbend_stream_handle(void);

void pp_seq_pitchbend_stream_handle(void)
{
    SequenceContext *context = seq.current_context;
    s32 i;
    for (i = 0; i < MX_COUNT(context->track_pitch_stream); i++) {
        u8 done = 0;
        MX_CHECK(i, context->track_pitch_stream);
        if (context->track_pitch_stream[i] != NULL) {
            do {
                const u8 *stream = (const u8 *)context->track_pitch_stream[i];
                u8 first = stream[0];
                u8 second = stream[1];
                if (first == 128 && second == 0) {
                    context->track_pitch_stream[i] = NULL;
                    done = 1;
                } else {
                    u32 now = (u32)context->track_whole[i] + context->half120;
                    u16 increment;
                    s32 width;
                    u32 deadline;
                    if (first & 128) {
                        increment = (u16)(((first & 127) << 8) | second);
                        width = 2;
                    } else {
                        increment = first;
                        width = 1;
                    }
                    deadline = context->track_pitch_time[i] + increment;
                    if (now >= deadline) {
                        s16 change;
                        context->track_pitch_stream[i] = (const u8 *)context->track_pitch_stream[i] + width;
                        context->track_pitch_time[i] = deadline;
                        stream = (const u8 *)context->track_pitch_stream[i];
                        first = stream[0];
                        second = stream[1];
                        if (first & 128) {
                            change = (s16)(((u32)first << 8) | second);
                            change = (s16)((u16)change << 1);
                            change = (s16)(change >> 1);
                            context->track_pitch_stream[i] = (const u8 *)context->track_pitch_stream[i] + 2;
                        } else {
                            change = first;
                            change = (s16)((u16)change << 9);
                            change = (s16)(change >> 9);
                            context->track_pitch_stream[i] = (const u8 *)context->track_pitch_stream[i] + 1;
                        }
                        context->track_pitch_value[i] = (u16)(context->track_pitch_value[i] + change);
                        pp_inpSetMidiCtrl(128, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_pitch_value[i] >> 7));
                        pp_inpSetMidiCtrl(129, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_pitch_value[i] & 127));
                    } else {
                        done = 1;
                    }
                }
            } while (!done);
        }
    }
}

PPRet pp_thunk_seq_pitchbend_stream_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    mxr_fix_context(seq.current_context);   /* the streams are song data: windows of the image */
    pp_seq_pitchbend_stream_handle();
    return r;
}
const PPPortInfo pp_info_seq_pitchbend_stream_handle = { "seq_pitchbend_stream_handle", 0x8001824Cu, "", 'v', 32, pp_thunk_seq_pitchbend_stream_handle, 'g' };
