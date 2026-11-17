/*
 * sndRemoveEmitter — MusyX API: removes a 3D emitter.
 *
 * When the engine is running, runs s3d_emitter_shutdown() under the engine
 * lock and returns 1; otherwise returns 0.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001D084 (108 bytes)  s3d_emitter_shutdown
 * ROM: 0x8001D4CC (76 bytes)  sndRemoveEmitter
 */
#include "pp_rt.h"

static void pp_s3d_emitter_shutdown(u32 state);
s32 pp_sndRemoveEmitter(u32 state);

static void pp_s3d_emitter_shutdown(u32 state)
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

s32 pp_sndRemoveEmitter(u32 state)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_s3d_emitter_shutdown(state);
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_sndRemoveEmitter(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndRemoveEmitter(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndRemoveEmitter = { "sndRemoveEmitter", 0x8001D4CCu, "i", 'i', 32, pp_thunk_sndRemoveEmitter, 'g' };
