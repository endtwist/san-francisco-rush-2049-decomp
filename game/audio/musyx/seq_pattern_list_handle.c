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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

u8 pp_seq_pattern_list_handle(void);

u8 pp_seq_pattern_list_handle(void)
{
    {
        s32 i;
        u8 first_loop;
        u8 active;
        u32 event;
        u32 sequence;
        u32 patterns;
        u32 pattern;
        u32 sum;
        first_loop = 1;
        active = 0;
        for (i = 0; i < 64; i++)
            {
                if (pp_ld_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/) != 0)
                    {
                        active = 1;
                        while (pp_ld_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 12 /*Track.time*/) + pp_ld_u32(LD(st_seq.current_context) + 288 /*Context.lookahead*/) >= pp_ld_u32(pp_ld_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/) + 0 /*SequenceEvent.time*/))
                            {
                                event = pp_ld_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/);
                                switch ((s32)pp_ld_u16(event + 8 /*SequenceEvent.code*/))
                                    {
                                        case 65535:
                                            pp_st_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/, 0);
                                        goto next_track;
                                        case 65534:
                                            if (pp_ld_u8(LD(st_seq.current_context) + 4037 /*Context.stop_loop*/) != 0)
                                                {
                                                    pp_st_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/, 0);
                                                    goto next_track;
                                                }
                                        pp_st_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/, pp_ld_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 0 /*Track.start*/) + (u32)(s32)pp_ld_u16(event + 10 /*SequenceEvent.value*/ + 0 /*.jump*/) * 12u);
                                        pp_st_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 12 /*Track.time*/, pp_ld_u32(pp_ld_u32(LD(st_seq.current_context) + 268 /*Context.sequence*/) + 20 /*SequenceHeader.loop_time*/));
                                        pp_st_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 8 /*Track.fraction*/, 0);
                                        if (first_loop)
                                            {
                                                first_loop = 0;
                                                seq_tempo_track_restart(pp_ld_u32(pp_ld_u32(LD(st_seq.current_context) + 268 /*Context.sequence*/) + 20 /*SequenceHeader.loop_time*/));
                                                ({ u32 _t1 = LD(st_seq.current_context) + 4038 /*Context.loop_count*/; u16 _o = LDR(seq_4046, _t1, loop_count); u16 _n = (u16)(_o + 1); STR(seq_4046, _t1, loop_count, _n); _o; });
                                            }
                                        break;
                                        default:
                                            sequence = pp_ld_u32(LD(st_seq.current_context) + 268 /*Context.sequence*/);
                                        patterns = sequence + pp_ld_u32(sequence + 4 /*SequenceHeader.patterns*/) * 1u;
                                        pattern = sequence + pp_ld_u32(patterns + pp_ld_u16(event + 8 /*SequenceEvent.code*/) * 4u) * 1u;
                                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 4 /*Playback.counter04*/, 0);
                                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 0 /*Playback.counter00*/, 0);
                                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 12 /*Playback.cursor*/, pattern + 12 /*Pattern.data*/);
                                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 8 /*Playback.counter08*/, 0);
                                        if (pp_ld_u32(pattern + 4 /*Pattern.optional04*/))
                                            {
                                                pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 16 /*Playback.optional10*/, pp_ld_u32(LD(st_seq.current_context) + 268 /*Context.sequence*/) + pp_ld_u32(pattern + 4 /*Pattern.optional04*/) * 1u);
                                            }
                                        else
                                            {
                                                pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 16 /*Playback.optional10*/, 0);
                                            }
                                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 28 /*Playback.counter1C*/, 0);
                                        pp_st_u16(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 24 /*Playback.value18*/, 8192);
                                        if (pp_ld_u32(pattern + 8 /*Pattern.optional08*/))
                                            {
                                                pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 20 /*Playback.optional14*/, pp_ld_u32(LD(st_seq.current_context) + 268 /*Context.sequence*/) + pp_ld_u32(pattern + 8 /*Pattern.optional08*/) * 1u);
                                            }
                                        else
                                            {
                                                pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 20 /*Playback.optional14*/, 0);
                                            }
                                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 32 /*Playback.counter20*/, 0);
                                        pp_st_u16(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 26 /*Playback.value1A*/, 0);
                                        sequence = pp_ld_u32(LD(st_seq.current_context) + 268 /*Context.sequence*/);
                                        pp_st_u8(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 36 /*Playback.channel*/, pp_ld_u8(sequence + pp_ld_u32(sequence + 8 /*SequenceHeader.channels*/) * 1u + (u32)i * 1u));
                                        pp_st_s8(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 37 /*Playback.second*/, pp_ld_s8(event + 10 /*SequenceEvent.value*/ + 0 /*.bytes*/ + 1 /*.second*/));
                                        pp_st_s8(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 38 /*Playback.first*/, pp_ld_s8(event + 10 /*SequenceEvent.value*/ + 0 /*.bytes*/ + 0 /*.first*/));
                                        pp_st_u8(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 39 /*Playback.index*/, (u8)i);
                                        if (pp_ld_u8(event + 4 /*SequenceEvent.program*/) != 255)
                                            {
                                                seq_program_change(LD(st_seq.current_context), pp_ld_u8(event + 4 /*SequenceEvent.program*/), pp_ld_u8(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 36 /*Playback.channel*/));
                                            }
                                        if (pp_ld_u8(event + 5 /*SequenceEvent.controller*/) != 255)
                                            {
                                                seq_channel_volume_set(pp_ld_u8(event + 5 /*SequenceEvent.controller*/), pp_ld_u8(LD(st_seq.current_context) + 1384 /*Context.playback*/ + (u32)i * 40u + 36 /*Playback.channel*/));
                                            }
                                        ({ u32 _t2 = LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 4 /*Track.cursor*/; u32 _o = LDR(seq_x, _t2, track_cursor); u32 _n = _o + 12; STR(seq_x, _t2, track_cursor, _n); _o; });
                                        break;
                                    }
                            }
                        sum = pp_ld_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 8 /*Track.fraction*/) + pp_ld_u32(LD(st_seq.current_context) + 280 /*Context.step_fraction*/);
                        pp_st_u32(LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 8 /*Track.fraction*/, sum & 65535);
                        ({ u32 _t3 = LD(st_seq.current_context) + 296 /*Context.tracks*/ + (u32)i * 16u + 12 /*Track.time*/; STR(seq_x, _t3, track_cursor, LDR(seq_x, _t3, track_cursor) + ((sum >> 16) + pp_ld_u32(LD(st_seq.current_context) + 284 /*Context.step_time*/))); });
                    }
next_track:
                ;
            }
        return active;
    }
}

PPRet pp_thunk_seq_pattern_list_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seq_pattern_list_handle();
    return r;
}
const PPPortInfo pp_info_seq_pattern_list_handle = { "seq_pattern_list_handle", 0x80018634u, "", 'i', 8, pp_thunk_seq_pattern_list_handle, 'g' };
