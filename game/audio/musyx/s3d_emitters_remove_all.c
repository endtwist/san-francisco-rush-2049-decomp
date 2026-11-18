/*
 * s3d_emitters_remove_all — MusyX 3D sound: removes every emitter on the
 * emitter list.
 *
 * Each emitter is removed with the sndRemoveEmitter() sequence (take the
 * engine lock if the engine is running, run s3d_emitter_shutdown, release
 * the lock).
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001D084 (108 bytes)  s3d_emitter_shutdown
 * ROM: 0x8001D4CC (76 bytes)  sndRemoveEmitter
 * ROM: 0x8001D578 (72 bytes)  s3d_emitters_remove_all
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_s3d_emitter_shutdown(u32 state);
static s32 pp_sndRemoveEmitter(u32 state);
void pp_s3d_emitters_remove_all(void);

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

static s32 pp_sndRemoveEmitter(u32 state)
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

void pp_s3d_emitters_remove_all(void)
{
    {
        u32 state;
        u32 next;
        state = LD(s3d.emitter_list);
        while (state != 0)
            {
                next = pp_ld_u32(state + 0 /*StateNode.next*/);
                pp_sndRemoveEmitter(state);
                state = next;
            }
    }
}

PPRet pp_thunk_s3d_emitters_remove_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_emitters_remove_all();
    return r;
}
const PPPortInfo pp_info_s3d_emitters_remove_all = { "s3d_emitters_remove_all", 0x8001D578u, "", 'v', 32, pp_thunk_s3d_emitters_remove_all, 'g' };
