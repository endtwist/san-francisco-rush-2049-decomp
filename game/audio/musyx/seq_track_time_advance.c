/*
 * seq_track_time_advance — MusyX sequencer: advances the time of every track
 * of the current sequence that still has a stream by the current tick step
 * (16.16, fraction and whole parts).
 *
 * ROM: 0x800180A0 (228 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_track_time_advance(void);

void pp_seq_track_time_advance(void)
{
    {
        s32 i;
        s32 sum;
        for (i = 0; i < 64; i++)
            {
                if (pp_ld_u32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 12 /*Track.active0C*/) || pp_ld_u32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.active10*/) || pp_ld_u32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.active14*/))
                    {
                        sum = (s32)(pp_ld_u32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 0 /*Track.fraction*/) + pp_ld_u32(LD(st_seq.current_context) + 280 /*Context.fraction118*/));
                        pp_st_u32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 0 /*Track.fraction*/, (u32)sum & 65535);
                        sum = sum >> 16;
                        pp_st_s32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 4 /*Track.whole*/, (s32)((u32)pp_ld_s32(LD(st_seq.current_context) + 1384 /*Context.tracks*/ + (u32)i * 40u + 4 /*Track.whole*/) + (u32)sum + (u32)pp_ld_s32(LD(st_seq.current_context) + 284 /*Context.whole11C*/)));
                    }
            }
    }
}

PPRet pp_thunk_seq_track_time_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_track_time_advance();
    return r;
}
const PPPortInfo pp_info_seq_track_time_advance = { "seq_track_time_advance", 0x800180A0u, "", 'v', 32, pp_thunk_seq_track_time_advance, 'g' };
