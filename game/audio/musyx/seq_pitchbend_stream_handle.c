/*
 * seq_pitchbend_stream_handle — MusyX sequencer: plays the pitch wheel
 * streams of the current sequence.
 *
 * Same stream format as seq_modwheel_stream_handle(): each due event adds a
 * signed change to the track's 14-bit wheel value, which is written to
 * controllers 128 (high 7 bits) and 129 (low 7 bits) of the track's channel.
 *
 * ROM: 0x8001824C (508 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"

void seq_pitchbend_stream_handle(void)
{
    SequenceContext *context = seq.current_context;
    s32 i;
    for (i = 0; i < MX_COUNT(context->track_pitch_stream); i++) {
        while (ARRAY_AT(context->track_pitch_stream, i) != NULL) {
            const u8 *stream = (const u8 *)ARRAY_AT(context->track_pitch_stream, i);
            u8 first = stream[0];
            u8 second = stream[1];
            u32 now;
            u16 increment;
            s32 width;
            u32 deadline;
            s16 change;
            if (first == 0x80 && second == 0) {
                ARRAY_AT(context->track_pitch_stream, i) = NULL;
                break;
            }
            now = (u32)context->track_whole[i] + context->tick_half;
            if (first & 0x80) {
                increment = (u16)(((first & 0x7F) << 8) | second);
                width = 2;
            } else {
                increment = first;
                width = 1;
            }
            deadline = context->track_pitch_time[i] + increment;
            if (now < deadline) {
                break;
            }
            ARRAY_AT(context->track_pitch_stream, i) = (u8 *)ARRAY_AT(context->track_pitch_stream, i) + width;
            context->track_pitch_time[i] = deadline;
            stream = (const u8 *)ARRAY_AT(context->track_pitch_stream, i);
            first = stream[0];
            second = stream[1];
            if (first & 0x80) {
                change = (s16)(((u32)first << 8) | second);
                change = (s16)((u16)change << 1);
                change = (s16)(change >> 1);
                ARRAY_AT(context->track_pitch_stream, i) = (u8 *)ARRAY_AT(context->track_pitch_stream, i) + 2;
            } else {
                change = first;
                change = (s16)((u16)change << 9);
                change = (s16)(change >> 9);
                ARRAY_AT(context->track_pitch_stream, i) = (u8 *)ARRAY_AT(context->track_pitch_stream, i) + 1;
            }
            context->track_pitch_value[i] = (u16)(context->track_pitch_value[i] + change);
            inpSetMidiCtrl(128, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_pitch_value[i] >> 7));
            inpSetMidiCtrl(129, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_pitch_value[i] & 0x7F));
        }
    }
}
