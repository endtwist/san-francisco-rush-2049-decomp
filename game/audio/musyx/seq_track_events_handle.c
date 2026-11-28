/*
 * seq_track_events_handle — MusyX sequencer: plays the note event streams of
 * the current sequence.
 *
 * For each of the 64 tracks runs every event that is due. Events are 4 bytes
 * (time delta, key, velocity) or 6 for notes (plus a length). Key and
 * velocity 255 end the track. A key with bit 7 set and velocity 0 is a
 * program change, with velocity 1 a controller 130 change, and with velocity
 * bit 7 set a controller change (controller = velocity & 127, value = key &
 * 127), except controller 104, which is the crossfade sync marker: it runs
 * the stored crossfade request, if any, with seqCrossFade. Anything else
 * is a note: unless the track is disabled in the 64-bit enable mask, key and
 * velocity are offset by the track's transpose and velocity offset and
 * clamped to 0..127, and a note node is allocated and the voice started with
 * synthStartSound on the channel's current program; the note's key-off
 * deadline is the event time plus the note length. Returns non-zero if any
 * track still has events.
 *
 * ROM: 0x80017D38 (872 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx_native.h"
#include "musyx.h"


/* the sequence being played (seq.current_context); the event streams are song data, read big-endian through the pointers of the
 * context */
#define CTX (seq.current_context)

u8 seq_track_events_handle(void)
{
    s32 i;
    s32 advance;
    s32 key;
    s32 velocity;
    s32 number;
    u8 channel;
    u8 active;
    u32 due;
    u32 program;
    u32 identifier;
    SequenceNode *note;
    active = 0;
    for (i = 0; i < 64; i++) {
        if (ARRAY_AT(CTX->track_events, i) != NULL)
            active = 1;
        while (ARRAY_AT(CTX->track_events, i) != NULL) {
            const u8 *events = (const u8 *)ARRAY_AT(CTX->track_events, i);
            due = CTX->track_event_time[i] + mxr_be16(events);
            if ((u32)CTX->track_whole[i] + CTX->tick_half < due)
                break;
            CTX->track_event_time[i] = due;
            channel = CTX->track_channel[i];
            key = events[2];
            velocity = events[3];
            if (key == 255 && velocity == 255) {
                ARRAY_AT(CTX->track_events, i) = NULL;
            } else {
                advance = 4;
                if ((key & 0x80) == 128 && velocity == 0) {
                    seq_program_change(CTX, (u8)(key & 0x7F), channel);
                } else if ((key & 0x80) == 128 && velocity == 1) {
                    seq_channel_ctrl130_set((u8)(key & 0x7F), channel);
                } else if ((key & 0x80) == 128 && (velocity & 0x80) == 128) {
                    if ((velocity & 0x7F) == 104) {
                        if (CTX->request_pending) {
                            seqCrossFade(&CTX->request, (u32 *)CTX->request_result, 1);
                            CTX->request_pending = 0;
                        }
                    } else {
                        inpSetMidiCtrl((u8)(velocity & 0x7F), channel, (u8)seq.current_index, (u8)(key & 0x7F));
                    }
                } else if (key != 0 || velocity != 0) {
                    u32 enabled[2];
                    advance = 6;
                    number = CTX->track_number[i];
                    enabled[0] = CTX->enabled;
                    enabled[1] = CTX->enabled_hi;
                    if (ARRAY_AT(enabled, pp_div_s32(number, 32)) & (1u << (number & 31 & 31))) {
                        program = ARRAY_AT(CTX->programs, channel);
                        if (program != 0xFFFFFFFFu) {
                            key = key + CTX->track_transpose[i];
                            key = key > 127 ? 127 : (key < 0 ? 0 : key);
                            velocity = velocity + CTX->track_velocity_offset[i];
                            velocity = velocity > 127 ? 127 : (velocity < 0 ? 0 : velocity);
                            note = seq_note_alloc();
                            if (note != NULL) {
                                identifier = synthStartSound(program, (u8)key, (u8)velocity, 64, channel, (u8)seq.current_index, 0, (u16)number, ARRAY_AT(CTX->track_volume_group, number), (s16)(seq.current_fade_out_active ? -1 : 0));
                                if (identifier != 0xFFFFFFFFu) {
                                    note->identifier = identifier;
                                    note->deadline = (s32)(mxr_be16(events + 4) + due);
                                    note->fraction = CTX->track_fraction[i];
                                    note->whole = CTX->track_whole[i];
                                } else {
                                    seq_note_free(note);
                                }
                            }
                        }
                    }
                }
                ARRAY_AT(CTX->track_events, i) = (void *)((const u8 *)ARRAY_AT(CTX->track_events, i) + advance);
            }
        }
    }
    return active;
}
