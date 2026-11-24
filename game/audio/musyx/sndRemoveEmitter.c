/*
 * sndRemoveEmitter — MusyX API: removes a 3D emitter.
 *
 * When the engine is running, runs s3d_emitter_shutdown() under the engine
 * lock and returns 1; otherwise returns 0.
 *
 * ROM: 0x8001D4CC (76 bytes)
 */
#include "native/types.h"
#include "musyx.h"


/* sndRemoveEmitter: shuts the emitter down under the engine's interrupt lock; 0 when the engine is not running */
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
