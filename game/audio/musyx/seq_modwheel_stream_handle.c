/*
 * seq_modwheel_stream_handle — MusyX sequencer: plays the modulation wheel
 * streams of the current sequence.
 *
 * For each of the 64 tracks with a stream, applies every event that is due.
 * An event is a time delta (1 byte, or 2 with bit 7 set) followed by a
 * signed change (1 or 2 bytes); the bytes 0x80 0x00 end the stream. The
 * change is added to the track's 14-bit wheel value, which is written to
 * controllers 1 (high 7 bits) and 33 (low 7 bits) of the track's channel.
 *
 * ROM: 0x80018448 (492 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"

void seq_modwheel_stream_handle(void)
{
    SequenceContext *context = seq.current_context;
    s32 i;
    for (i = 0; i < MX_COUNT(context->track_mod_stream); i++) {
        while (ARRAY_AT(context->track_mod_stream, i) != NULL) {
            const u8 *stream = (const u8 *)ARRAY_AT(context->track_mod_stream, i);
            u8 first = stream[0];
            u8 second = stream[1];
            u32 now;
            s16 increment;
            s32 width;
            u32 deadline;
            s16 change;
            if (first == 0x80 && second == 0) {
                ARRAY_AT(context->track_mod_stream, i) = NULL;
                break;
            }
            now = (u32)context->track_whole[i] + context->tick_half;
            if (first & 0x80) {
                increment = (s16)(((first & 0x7F) << 8) | second);
                width = 2;
            } else {
                increment = first;
                width = 1;
            }
            deadline = context->track_mod_time[i] + (u32)increment;
            if (now < deadline) {
                break;
            }
            ARRAY_AT(context->track_mod_stream, i) = (u8 *)ARRAY_AT(context->track_mod_stream, i) + width;
            context->track_mod_time[i] = deadline;
            stream = (const u8 *)ARRAY_AT(context->track_mod_stream, i);
            first = stream[0];
            second = stream[1];
            if (first & 0x80) {
                change = (s16)(u16)((((u32)first << 8) | second) << 1);
                change = (s16)(change >> 1);
                ARRAY_AT(context->track_mod_stream, i) = (u8 *)ARRAY_AT(context->track_mod_stream, i) + 2;
            } else {
                change = (s8)first;
                ARRAY_AT(context->track_mod_stream, i) = (u8 *)ARRAY_AT(context->track_mod_stream, i) + 1;
            }
            context->track_mod_value[i] = (u16)(context->track_mod_value[i] + change);
            inpSetMidiCtrl(1, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_mod_value[i] >> 7));
            inpSetMidiCtrl(33, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_mod_value[i] & 0x7F));
        }
    }
}
