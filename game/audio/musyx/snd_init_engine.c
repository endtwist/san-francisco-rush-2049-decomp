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

s32 pp_snd_init_engine(u32 frequency);

s32 pp_snd_init_engine(u32 frequency)
{
    {
        pp_call_v(0x80014E10u, "", "dataInitStack", 0);
        pp_call_v(0x80017108u, "", "dataInit", 0);
        pp_call_v(0x800199F4u, "", "seqInit", 0);
        pp_st_u8(0x8004BE94u, 0);
        pp_call_v(0x8001C1D8u, "i", "synthInit", 1, pp_ai(frequency));
        pp_call_v(0x8001C390u, "", "streamInit", 0);
        pp_call_v(0x8001E0C0u, "", "s3dInit", 0);
        pp_st_u8(0x8002C630u, 1);
        return 0;
    }
}

PPRet pp_thunk_snd_init_engine(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_init_engine(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_init_engine = { "snd_init_engine", 0x800107E0u, "i", 'i', 32, pp_thunk_snd_init_engine, 'g' };
