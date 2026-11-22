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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
s32 pp_synthSendKeyOff(u32 key);

static void pp_s3d_emitter_shutdown(Emitter *state);
s32 pp_sndRemoveEmitter(Emitter *state);

/* s3d_emitter_shutdown @ 0x8001D084: unlinks `state` from the emitter list, drops the transient flag bits and keys its voice off */
static void pp_s3d_emitter_shutdown(Emitter *state)
{
    if (state->next != NULL)
        state->next->previous = state->previous;
    if (state->previous != NULL)
        state->previous->next = state->next;
    else
        s3d.emitter_list = state->next;
    state->flags &= 65535u;
    if (state->handle != 4294967295u)
        pp_synthSendKeyOff(state->handle);
}

/* sndRemoveEmitter @ 0x8001D4CC: shuts the emitter down under the engine's interrupt lock; 0 when the engine is not running */
s32 pp_sndRemoveEmitter(Emitter *state)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_s3d_emitter_shutdown(state);
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}

PPRet pp_thunk_sndRemoveEmitter(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndRemoveEmitter((Emitter *)nat_obj_at(NAT_SID_Emitter, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_sndRemoveEmitter = { "sndRemoveEmitter", 0x8001D4CCu, "i", 'i', 32, pp_thunk_sndRemoveEmitter, 'g' };
