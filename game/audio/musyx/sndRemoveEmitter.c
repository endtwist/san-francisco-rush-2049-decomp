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
#include "state.h"
#include "rom_calls.h"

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
            ST(s3d.emitter_list, pp_ld_u32(state + 0 /*StateNode.next*/));
        pp_st_u32(state + 8 /*StateNode.flags08*/, pp_ld_u32(state + 8 /*StateNode.flags08*/) & 65535);
        if (pp_ld_u32(state + 52 /*StateNode.identifier34*/) != 4294967295u)
            synthSendKeyOff(pp_ld_u32(state + 52 /*StateNode.identifier34*/));
    }
}

s32 pp_sndRemoveEmitter(u32 state)
{
    {
        if (LD(snd_engine.initialized))
            {
                hwDisableIrq();
                pp_s3d_emitter_shutdown(state);
                hwEnableIrq();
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
