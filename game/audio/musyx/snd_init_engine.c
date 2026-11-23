/*
 * snd_init_engine — MusyX: second half of the engine start-up, shared by
 * sndInit() and snd_reinit().
 *
 * Initialises the group stack, the data registries, the sequencer, the synth
 * (at `frequency`), the stream records and the 3D sound lists, clears the
 * idle-check flag (voice_alloc_lock.alloc_locked) and finally marks the engine running
 * (snd_engine.initialized). Returns 0.
 *
 * ROM: 0x800107E0 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_dataInitStack(void);
void pp_dataInit(void);
void pp_seqInit(void);
void pp_synthInit(u32 configuration);
void pp_streamInit(void);
void pp_s3dInit(void);

s32 pp_snd_init_engine(u32 frequency);

s32 pp_snd_init_engine(u32 frequency)
{
    pp_dataInitStack();
    pp_dataInit();
    pp_seqInit();
    voice_alloc_lock.alloc_locked = 0;
    pp_synthInit(frequency);
    pp_streamInit();
    pp_s3dInit();
    snd_engine.initialized = 1;
    return 0;
}
