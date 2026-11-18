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
#include "state.h"
#include "rom_calls.h"

u8 pp_seq_track_events_handle(void);

u8 pp_seq_track_events_handle(void)
{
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
        u32 note;
        active = 0;
        for (i = 0; i < 64; i++)
            {
                if (pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) != 0)
                    active = 1;
                while (pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) != 0)
                    {
                        due = pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 8 /*SequenceTrack.event_time*/) + pp_ld_u16(pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/));
                        if (pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 0 /*SequenceTrack.time*/ + 4 /*SequenceTime.whole*/) + pp_ld_u32(LD(st_seq.current_context) + 288 /*SequenceContext.lookahead*/) < due)
                            break;
                        pp_st_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 8 /*SequenceTrack.event_time*/, due);
                        channel = pp_ld_u8(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 36 /*SequenceTrack.channel*/);
                        key = pp_ld_u8(pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) + 2 * 1u);
                        velocity = pp_ld_u8(pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) + 3 * 1u);
                        if (key == 255 && velocity == 255)
                            {
                                pp_st_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/, 0);
                            }
                        else
                            {
                                advance = 4;
                                if ((key & 128) == 128 && velocity == 0)
                                    {
                                        seq_program_change(LD(st_seq.current_context), (u8)(key & 127), channel);
                                    }
                                else
                                    if ((key & 128) == 128 && velocity == 1)
                                        {
                                            seq_channel_ctrl130_set((u8)(key & 127), channel);
                                        }
                                    else
                                        if ((key & 128) == 128 && (velocity & 128) == 128)
                                            {
                                                if ((velocity & 127) == 104)
                                                    {
                                                        if (pp_ld_u8(LD(st_seq.current_context) + 4084 /*SequenceContext.pending*/))
                                                            {
                                                                seqCrossFade(LD(st_seq.current_context) + 4040 /*SequenceContext.request*/, pp_ld_u32(LD(st_seq.current_context) + 4080 /*SequenceContext.result*/), 1);
                                                                pp_st_u8(LD(st_seq.current_context) + 4084 /*SequenceContext.pending*/, 0);
                                                            }
                                                    }
                                                else
                                                    {
                                                        inpSetMidiCtrl((u8)(velocity & 127), channel, pp_ld_u8(0x8004BE7Bu), (u8)(key & 127));
                                                    }
                                            }
                                        else
                                            if (key != 0 || velocity != 0)
                                                {
                                                    advance = 6;
                                                    number = pp_ld_u8(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 39 /*SequenceTrack.number*/);
                                                    if (pp_ld_u32(LD(st_seq.current_context) + 272 /*SequenceContext.enabled*/ + (u32)pp_div_s32(number, 32) * 4u) & (1u << (number & 31 & 31)))
                                                        {
                                                            program = pp_ld_u32(LD(st_seq.current_context) + 3968 /*SequenceContext.programs*/ + channel * 4u);
                                                            if (program != 4294967295u)
                                                                {
                                                                    key = key + pp_ld_s8(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 38 /*SequenceTrack.transpose*/);
                                                                    key = key > 127 ? 127 : (key < 0 ? 0 : key);
                                                                    velocity = velocity + pp_ld_s8(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 37 /*SequenceTrack.velocity_offset*/);
                                                                    velocity = velocity > 127 ? 127 : (velocity < 0 ? 0 : velocity);
                                                                    note = seq_note_alloc();
                                                                    if (note != 0)
                                                                        {
                                                                            identifier = synthStartSound(program, (u8)key, (u8)velocity, 64, channel, (u8)LD(st_seq.current_index), 0, (u16)number, pp_ld_u8(LD(st_seq.current_context) + 1320 /*SequenceContext.groups*/ + (u32)number * 1u), (s16)(LD(st_seq.current_fade_out_active) ? -1 : 0));
                                                                            if (identifier != 4294967295u)
                                                                                {
                                                                                    pp_st_u32(note + 8 /*SequenceNote.identifier*/, identifier);
                                                                                    pp_st_u32(note + 12 /*SequenceNote.due*/, pp_ld_u16(pp_ld_u32(LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) + 4 * 1u) + due);
                                                                                    pp_copy(note + 16 /*SequenceNote.time*/, LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 0 /*SequenceTrack.time*/, 8u);
                                                                                }
                                                                            else
                                                                                seq_note_free(note);
                                                                        }
                                                                }
                                                        }
                                                }
                                ({ u32 _t1 = LD(st_seq.current_context) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)advance * 1u); });
                            }
                    }
            }
        return active;
    }
}

PPRet pp_thunk_seq_track_events_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seq_track_events_handle();
    return r;
}
const PPPortInfo pp_info_seq_track_events_handle = { "seq_track_events_handle", 0x80017D38u, "", 'i', 8, pp_thunk_seq_track_events_handle, 'g' };
