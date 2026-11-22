/*
 * sndSeqPlayEx — MusyX API: starts a song.
 *
 * Calls seqPlaySong() for sound group `group` and program `item` with the
 * stream `stream` and the options record `options`, letting it take the
 * engine lock. Returns the sequence id or -1.
 *
 * ROM: 0x800156E8 (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "native/nat_seq.h"

s32 pp_seqPlaySong(u16 id, u16 program_id, const u8 *stream, const SequenceOptions *options, u8 unlocked);

s32 pp_sndSeqPlayEx(u16 group, u16 item, const u8 *stream, const SequenceOptions *options);

s32 pp_sndSeqPlayEx(u16 group, u16 item, const u8 *stream, const SequenceOptions *options)
{
    return pp_seqPlaySong(group, item, stream, options, 0);
}

PPRet pp_thunk_sndSeqPlayEx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndSeqPlayEx((u16)a[0].v.i, (u16)a[1].v.i, mxr_ptr(a[2].v.i), nat_seq_options_view(a[3].v.i));
    return r;
}
const PPPortInfo pp_info_sndSeqPlayEx = { "sndSeqPlayEx", 0x800156E8u, "iiii", 'i', 32, pp_thunk_sndSeqPlayEx, 'g' };
