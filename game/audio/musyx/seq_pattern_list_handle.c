/*
 * seq_pattern_list_handle — MusyX sequencer: steps the pattern arrangement
 * list of each track.
 *
 * For each of the 64 tracks that has a list, runs the 12-byte events that
 * are due. Code 0xFFFF ends the track. Code 0xFFFE loops: the track jumps
 * back by the event's jump value and its time is set to the sequence's loop
 * time (or the track ends if the stop-loop flag is set); the first looping
 * track also restarts the tempo track and counts the loop. Any other code
 * starts that pattern: the track's playback state gets the pattern's event
 * stream and optional pitch and modulation streams, its channel, and the
 * transpose and velocity offset from the event; the event can also change
 * the channel's program and volume (255 means leave alone). Returns non-zero
 * if any track still has a list.
 *
 * ROM: 0x80018634 (840 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_seq_program_change(SequenceContext *context, u8 program, u8 channel);
void pp_seq_channel_volume_set(u8 channel, u8 value);
void pp_seq_tempo_track_restart(u32 value);

u8 pp_seq_pattern_list_handle(void);

/* the song data is big-endian bytes: an event of the list is {time u32, program u8, controller u8, pad 2, code u16, value 2 bytes} */
static const u8 *song_at(const u8 *base, u32 offset) { return base + offset; }

u8 pp_seq_pattern_list_handle(void)
{
    SequenceContext *context = seq.current_context;
    u8 first_loop = 1;
    u8 active = 0;
    s32 i;
    for (i = 0; i < MX_COUNT(context->list_cursor); i++) {
        u8 ended = 0;
        MX_CHECK(i, context->list_cursor);
        if (context->list_cursor[i] == NULL)
            continue;
        active = 1;
        while (!ended && context->list_time[i] + context->half120 >= mxr_be32((const u8 *)context->list_cursor[i])) {
            const u8 *event = (const u8 *)context->list_cursor[i];
            const u8 *sequence = (const u8 *)context->sequence_data;
            switch ((s32)mxr_be16(event + 8)) {
            case 65535:
                context->list_cursor[i] = NULL;
                ended = 1;
                break;
            case 65534:
                if (context->state != 0) {
                    context->list_cursor[i] = NULL;
                    ended = 1;
                    break;
                }
                context->list_cursor[i] = (const u8 *)context->list_start[i] + (u32)(s32)mxr_be16(event + 10) * 12u;
                context->list_time[i] = mxr_be32(sequence + 20);
                context->list_fraction[i] = 0;
                if (first_loop) {
                    first_loop = 0;
                    pp_seq_tempo_track_restart(mxr_be32(sequence + 20));
                    context->loop_count = (u16)(context->loop_count + 1);
                }
                break;
            default: {
                const u8 *patterns = song_at(sequence, mxr_be32(sequence + 4));
                const u8 *pattern = song_at(sequence, mxr_be32(patterns + mxr_be16(event + 8) * 4u));
                u32 optional;
                context->track_whole[i] = 0;
                context->track_fraction[i] = 0;
                context->track_events[i] = pattern + 12;
                context->track_event_time[i] = 0;
                optional = mxr_be32(pattern + 4);
                context->track_pitch_stream[i] = optional ? (void *)song_at(sequence, optional) : NULL;
                context->track_pitch_time[i] = 0;
                context->track_pitch_value[i] = 8192;
                optional = mxr_be32(pattern + 8);
                context->track_mod_stream[i] = optional ? (void *)song_at(sequence, optional) : NULL;
                context->track_mod_time[i] = 0;
                context->track_mod_value[i] = 0;
                context->track_channel[i] = song_at(sequence, mxr_be32(sequence + 8))[i];
                context->track_velocity_offset[i] = (s8)event[11];
                context->track_transpose[i] = (s8)event[10];
                context->track_number[i] = (u8)i;
                if (event[4] != 255)
                    pp_seq_program_change(context, event[4], context->track_channel[i]);
                if (event[5] != 255)
                    pp_seq_channel_volume_set(event[5], context->track_channel[i]);
                context->list_cursor[i] = (const u8 *)context->list_cursor[i] + 12;
                break;
            }
            }
        }
        if (!ended) {
            u32 sum = context->list_fraction[i] + context->fraction118;
            context->list_fraction[i] = sum & 65535;
            context->list_time[i] += (sum >> 16) + (u32)context->whole11C;
        }
    }
    return active;
}

PPRet pp_thunk_seq_pattern_list_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    mxr_fix_context(seq.current_context);   /* the lists and the sequence are song data: windows of the image */
    r.i = pp_seq_pattern_list_handle();
    return r;
}
const PPPortInfo pp_info_seq_pattern_list_handle = { "seq_pattern_list_handle", 0x80018634u, "", 'i', 8, pp_thunk_seq_pattern_list_handle, 'g' };
