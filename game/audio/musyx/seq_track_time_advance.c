/*
 * seq_track_time_advance — MusyX sequencer: advances the time of every track
 * of the current sequence that still has a stream by the current tick step
 * (16.16, fraction and whole parts).
 *
 * ROM: 0x800180A0 (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_seq_track_time_advance(void);

void pp_seq_track_time_advance(void)
{
    SequenceContext *ctx = seq.current_context;
    s32 i;
    s32 sum;
    for (i = 0; i < 64; i++) {
        if (ctx->track_events[i] || ctx->track_pitch_stream[i] || ctx->track_mod_stream[i]) {
            sum = (s32)(ctx->track_fraction[i] + ctx->fraction118);
            ctx->track_fraction[i] = (u32)sum & 65535;
            sum = sum >> 16;
            ctx->track_whole[i] = (s32)((u32)ctx->track_whole[i] + (u32)sum + (u32)ctx->whole11C);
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
