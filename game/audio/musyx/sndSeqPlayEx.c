/*
 * sndSeqPlayEx — MusyX API: starts a song.
 *
 * Calls seqPlaySong() for sound group `group` and program `item` with the
 * stream `context` and the options record `option`, letting it take the
 * engine lock. Returns the sequence id or -1.
 *
 * ROM: 0x800156E8 (56 bytes)
 */
#include "pp_rt.h"

s32 pp_sndSeqPlayEx(u16 group, u16 item, u32 context, u32 option);

s32 pp_sndSeqPlayEx(u16 group, u16 item, u32 context, u32 option)
{
    {
        return (s32)pp_call_i(0x8001558Cu, "iiiii", "seqPlaySong", 5, pp_ai(group), pp_ai(item), pp_ai(context), pp_ai(option), pp_ai(0));
    }
}

PPRet pp_thunk_sndSeqPlayEx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndSeqPlayEx((u16)a[0].v.i, (u16)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqPlayEx = { "sndSeqPlayEx", 0x800156E8u, "iiii", 'i', 32, pp_thunk_sndSeqPlayEx, 'g' };
