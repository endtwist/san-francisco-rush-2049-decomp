/*
 * s3d_emitter_shutdown — MusyX 3D sound: removes an emitter.
 *
 * Unlinks it from the emitter list (head 0x8004FD50), keeps only the low 16
 * flag bits and, if it has a voice, keys it off with synthSendKeyOff().
 *
 * ROM: 0x8001D084 (108 bytes)
 */
#include "pp_rt.h"

void pp_s3d_emitter_shutdown(u32 state);

void pp_s3d_emitter_shutdown(u32 state)
{
    {
        if (pp_ld_u32(state + 0 /*StateNode.next*/) != 0)
            pp_st_u32(pp_ld_u32(state + 0 /*StateNode.next*/) + 4 /*StateNode.previous*/, pp_ld_u32(state + 4 /*StateNode.previous*/));
        if (pp_ld_u32(state + 4 /*StateNode.previous*/) != 0)
            pp_st_u32(pp_ld_u32(state + 4 /*StateNode.previous*/) + 0 /*StateNode.next*/, pp_ld_u32(state + 0 /*StateNode.next*/));
        else
            pp_st_u32(0x8004FD50u, pp_ld_u32(state + 0 /*StateNode.next*/));
        pp_st_u32(state + 8 /*StateNode.flags08*/, pp_ld_u32(state + 8 /*StateNode.flags08*/) & 65535);
        if (pp_ld_u32(state + 52 /*StateNode.identifier34*/) != 4294967295u)
            (s32)pp_call_i(0x8001B8C4u, "i", "synthSendKeyOff", 1, pp_ai(pp_ld_u32(state + 52 /*StateNode.identifier34*/)));
    }
}

PPRet pp_thunk_s3d_emitter_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_emitter_shutdown(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_s3d_emitter_shutdown = { "s3d_emitter_shutdown", 0x8001D084u, "i", 'v', 32, pp_thunk_s3d_emitter_shutdown, 'g' };
