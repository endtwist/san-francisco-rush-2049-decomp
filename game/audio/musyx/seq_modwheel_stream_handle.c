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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

void pp_seq_modwheel_stream_handle(void);

void pp_seq_modwheel_stream_handle(void)
{
    SequenceContext *context = seq.current_context;
    s32 i;
    for (i = 0; i < MX_COUNT(context->track_mod_stream); i++) {
        u8 done = 0;
        MX_CHECK(i, context->track_mod_stream);
        if (context->track_mod_stream[i] != NULL) {
            do {
                const u8 *stream = (const u8 *)context->track_mod_stream[i];
                u8 first = stream[0];
                u8 second = stream[1];
                if (first == 128 && second == 0) {
                    context->track_mod_stream[i] = NULL;
                    done = 1;
                } else {
                    u32 now = (u32)context->track_whole[i] + context->half120;
                    s16 increment;
                    s32 width;
                    u32 deadline;
                    if (first & 128) {
                        increment = (s16)(((first & 127) << 8) | second);
                        width = 2;
                    } else {
                        increment = first;
                        width = 1;
                    }
                    deadline = context->track_mod_time[i] + (u32)increment;
                    if (now >= deadline) {
                        s16 change;
                        context->track_mod_stream[i] = (const u8 *)context->track_mod_stream[i] + width;
                        context->track_mod_time[i] = deadline;
                        stream = (const u8 *)context->track_mod_stream[i];
                        first = stream[0];
                        second = stream[1];
                        if (first & 128) {
                            change = (s16)(u16)((((u32)first << 8) | second) << 1);
                            change = (s16)(change >> 1);
                            context->track_mod_stream[i] = (const u8 *)context->track_mod_stream[i] + 2;
                        } else {
                            change = (s8)first;
                            context->track_mod_stream[i] = (const u8 *)context->track_mod_stream[i] + 1;
                        }
                        context->track_mod_value[i] = (u16)(context->track_mod_value[i] + change);
                        pp_inpSetMidiCtrl(1, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_mod_value[i] >> 7));
                        pp_inpSetMidiCtrl(33, context->track_channel[i], (u8)seq.current_index, (u8)(context->track_mod_value[i] & 127));
                    } else {
                        done = 1;
                    }
                }
            } while (!done);
        }
    }
}

PPRet pp_thunk_seq_modwheel_stream_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    mxr_fix_context(seq.current_context);   /* the streams are song data: windows of the image */
    pp_seq_modwheel_stream_handle();
    return r;
}
const PPPortInfo pp_info_seq_modwheel_stream_handle = { "seq_modwheel_stream_handle", 0x80018448u, "", 'v', 32, pp_thunk_seq_modwheel_stream_handle, 'g' };
