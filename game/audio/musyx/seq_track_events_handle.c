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
                if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) != 0)
                    active = 1;
                while (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) != 0)
                    {
                        due = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 8 /*SequenceTrack.event_time*/) + pp_ld_u16(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/));
                        if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 0 /*SequenceTrack.time*/ + 4 /*SequenceTime.whole*/) + pp_ld_u32(pp_ld_u32(0x8004BE80u) + 288 /*SequenceContext.lookahead*/) < due)
                            break;
                        pp_st_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 8 /*SequenceTrack.event_time*/, due);
                        channel = pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 36 /*SequenceTrack.channel*/);
                        key = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) + 2 * 1u);
                        velocity = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) + 3 * 1u);
                        if (key == 255 && velocity == 255)
                            {
                                pp_st_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/, 0);
                            }
                        else
                            {
                                advance = 4;
                                if ((key & 128) == 128 && velocity == 0)
                                    {
                                        pp_call_v(0x80017720u, "iii", "seq_program_change", 3, pp_ai(pp_ld_u32(0x8004BE80u)), pp_ai((u8)(key & 127)), pp_ai(channel));
                                    }
                                else
                                    if ((key & 128) == 128 && velocity == 1)
                                        {
                                            pp_call_v(0x800177ECu, "ii", "seq_channel_ctrl130_set", 2, pp_ai((u8)(key & 127)), pp_ai(channel));
                                        }
                                    else
                                        if ((key & 128) == 128 && (velocity & 128) == 128)
                                            {
                                                if ((velocity & 127) == 104)
                                                    {
                                                        if (pp_ld_u8(pp_ld_u32(0x8004BE80u) + 4084 /*SequenceContext.pending*/))
                                                            {
                                                                pp_call_v(0x80019490u, "iii", "seqCrossFade", 3, pp_ai(pp_ld_u32(0x8004BE80u) + 4040 /*SequenceContext.request*/), pp_ai(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 4080 /*SequenceContext.result*/)), pp_ai(1));
                                                                pp_st_u8(pp_ld_u32(0x8004BE80u) + 4084 /*SequenceContext.pending*/, 0);
                                                            }
                                                    }
                                                else
                                                    {
                                                        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai((u8)(velocity & 127)), pp_ai(channel), pp_ai(pp_ld_u8(0x8004BE7Bu)), pp_ai((u8)(key & 127)));
                                                    }
                                            }
                                        else
                                            if (key != 0 || velocity != 0)
                                                {
                                                    advance = 6;
                                                    number = pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 39 /*SequenceTrack.number*/);
                                                    if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 272 /*SequenceContext.enabled*/ + (u32)pp_div_s32(number, 32) * 4u) & (1u << (number & 31 & 31)))
                                                        {
                                                            program = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3968 /*SequenceContext.programs*/ + channel * 4u);
                                                            if (program != 4294967295u)
                                                                {
                                                                    key = key + pp_ld_s8(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 38 /*SequenceTrack.transpose*/);
                                                                    key = key > 127 ? 127 : (key < 0 ? 0 : key);
                                                                    velocity = velocity + pp_ld_s8(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 37 /*SequenceTrack.velocity_offset*/);
                                                                    velocity = velocity > 127 ? 127 : (velocity < 0 ? 0 : velocity);
                                                                    note = pp_call_i(0x800173B4u, "", "seq_note_alloc", 0);
                                                                    if (note != 0)
                                                                        {
                                                                            identifier = pp_call_i(0x8001A270u, "iiiiiiiiii", "synthStartSound", 10, pp_ai(program), pp_ai((u8)key), pp_ai((u8)velocity), pp_ai(64), pp_ai(channel), pp_ai((u8)pp_ld_u32(0x8004BE78u)), pp_ai(0), pp_ai((u16)number), pp_ai(pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1320 /*SequenceContext.groups*/ + (u32)number * 1u)), pp_ai((u32)(s16)(pp_ld_u8(0x8004BE7Cu) ? -1 : 0)));
                                                                            if (identifier != 4294967295u)
                                                                                {
                                                                                    pp_st_u32(note + 8 /*SequenceNote.identifier*/, identifier);
                                                                                    pp_st_u32(note + 12 /*SequenceNote.due*/, pp_ld_u16(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/) + 4 * 1u) + due);
                                                                                    pp_copy(note + 16 /*SequenceNote.time*/, pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 0 /*SequenceTrack.time*/, 8u);
                                                                                }
                                                                            else
                                                                                pp_call_v(0x80017410u, "i", "seq_note_free", 1, pp_ai(note));
                                                                        }
                                                                }
                                                        }
                                                }
                                ({ u32 _t1 = pp_ld_u32(0x8004BE80u) + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)advance * 1u); });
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
