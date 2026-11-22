/*
 * snd_init_engine — MusyX: second half of the engine start-up, shared by
 * sndInit() and snd_reinit().
 *
 * Initialises the group stack, the data registries, the sequencer, the synth
 * (at `frequency`), the stream records and the 3D sound lists, clears the
 * idle-check flag (0x8004BE94) and finally marks the engine running
 * (0x8002C630). Returns 0.
 *
 * ROM: 0x800107E0 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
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
    voice_pool_8004BE94.alloc_locked = 0;
    pp_synthInit(frequency);
    pp_streamInit();
    pp_s3dInit();
    snd_engine.initialized = 1;
    return 0;
}

PPRet pp_thunk_snd_init_engine(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_init_engine(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_init_engine = { "snd_init_engine", 0x800107E0u, "i", 'i', 32, pp_thunk_snd_init_engine, 'g' };
