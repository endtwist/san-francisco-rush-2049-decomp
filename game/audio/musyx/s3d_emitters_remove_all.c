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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_s3d.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
s32 pp_synthSendKeyOff(u32 key);

static void pp_s3d_emitter_shutdown(Emitter *state);
static s32 pp_sndRemoveEmitter(Emitter *state);
void pp_s3d_emitters_remove_all(void);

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

/* sndRemoveEmitter @ 0x8001D4CC */
static s32 pp_sndRemoveEmitter(Emitter *state)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_s3d_emitter_shutdown(state);
        pp_hwEnableIrq();
        return 1;
    }
    return 0;
}

/* s3d_emitters_remove_all @ 0x8001D578: removes every emitter of the list (each one's successor is read before it is unlinked) */
void pp_s3d_emitters_remove_all(void)
{
    Emitter *state;
    Emitter *next;
    state = nat_emitter(s3d.emitter_list);
    while (state != NULL) {
        next = state->next;
        pp_sndRemoveEmitter(state);
        state = next;
    }
}

PPRet pp_thunk_s3d_emitters_remove_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_emitters_remove_all();
    return r;
}
const PPPortInfo pp_info_s3d_emitters_remove_all = { "s3d_emitters_remove_all", 0x8001D578u, "", 'v', 32, pp_thunk_s3d_emitters_remove_all, 'g' };
