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
 * the stored crossfade request, if any, with seqCrossFade(). Anything else
 * is a note: unless the track is disabled in the 64-bit enable mask, key and
 * velocity are offset by the track's transpose and velocity offset and
 * clamped to 0..127, and a note node is allocated and the voice started with
 * synthStartSound() on the channel's current program; the note's key-off
 * deadline is the event time plus the note length. Returns non-zero if any
 * track still has events.
 *
 * ROM: 0x80017D38 (872 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_seq_note_free(SequenceNode *node);
void pp_seqCrossFade(const SequenceRequest *state, u32 *result, u8 unlocked);
SequenceNode *pp_seq_note_alloc(void);
u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset);
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);
void pp_seq_channel_ctrl130_set(u8 channel, u8 value);
void pp_seq_program_change(SequenceContext *context, u8 program, u8 channel);

u8 pp_seq_track_events_handle(void);

/* the sequence being played (seq.current_context); the event streams are song data, read big-endian through the pointers of the
 * context (window pointers under the harness, see mxr_fix_context) */
#define CTX (seq.current_context)

/* seq_track_events_handle @ 0x80017D38 */
u8 pp_seq_track_events_handle(void)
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
        if (NAT_AT(CTX->track_events, i) != NULL)
            active = 1;
        while (NAT_AT(CTX->track_events, i) != NULL) {
            const u8 *events = (const u8 *)CTX->track_events[i];
            due = CTX->track_event_time[i] + mxr_be16(events);
            if ((u32)CTX->track_whole[i] + CTX->half120 < due)
                break;
            CTX->track_event_time[i] = due;
            channel = CTX->track_channel[i];
            key = events[2];
            velocity = events[3];
            if (key == 255 && velocity == 255) {
                CTX->track_events[i] = NULL;
            } else {
                advance = 4;
                if ((key & 128) == 128 && velocity == 0) {
                    pp_seq_program_change(CTX, (u8)(key & 127), channel);
                } else if ((key & 128) == 128 && velocity == 1) {
                    pp_seq_channel_ctrl130_set((u8)(key & 127), channel);
                } else if ((key & 128) == 128 && (velocity & 128) == 128) {
                    if ((velocity & 127) == 104) {
                        if (CTX->request_pending) {
                            pp_seqCrossFade(&CTX->request, (u32 *)CTX->request_result, 1);
                            CTX->request_pending = 0;
                        }
                    } else {
                        pp_inpSetMidiCtrl((u8)(velocity & 127), channel, (u8)seq.current_index, (u8)(key & 127));
                    }
                } else if (key != 0 || velocity != 0) {
                    u32 enabled[2];
                    advance = 6;
                    number = CTX->track_number[i];
                    enabled[0] = CTX->enabled;
                    enabled[1] = CTX->second114;
                    if (NAT_AT(enabled, pp_div_s32(number, 32)) & (1u << (number & 31 & 31))) {
                        program = NAT_AT(CTX->programs, channel);
                        if (program != 4294967295u) {
                            key = key + CTX->track_transpose[i];
                            key = key > 127 ? 127 : (key < 0 ? 0 : key);
                            velocity = velocity + CTX->track_velocity_offset[i];
                            velocity = velocity > 127 ? 127 : (velocity < 0 ? 0 : velocity);
                            note = pp_seq_note_alloc();
                            if (note != NULL) {
                                identifier = pp_synthStartSound(program, (u8)key, (u8)velocity, 64, channel, (u8)seq.current_index, 0, (u16)number, NAT_AT(CTX->channels528, number), (s16)(seq.current_fade_out_active ? -1 : 0));
                                if (identifier != 4294967295u) {
                                    note->identifier = identifier;
                                    note->deadline = (s32)(mxr_be16(events + 4) + due);
                                    note->fraction = CTX->track_fraction[i];
                                    note->whole = CTX->track_whole[i];
                                } else {
                                    pp_seq_note_free(note);
                                }
                            }
                        }
                    }
                }
                CTX->track_events[i] = (void *)((const u8 *)CTX->track_events[i] + advance);
            }
        }
    }
    return active;
}

PPRet pp_thunk_seq_track_events_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    if (seq.current_context) {
        s32 i;
        for (i = 0; i < 64; i++)
            mxr_fix(&seq.current_context->track_events[i]);   /* the only stream pointers the function reads */
    }
    r.i = pp_seq_track_events_handle();
    return r;
}
const PPPortInfo pp_info_seq_track_events_handle = { "seq_track_events_handle", 0x80017D38u, "", 'i', 8, pp_thunk_seq_track_events_handle, 'g' };
