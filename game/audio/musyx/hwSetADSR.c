/*
 * hwSetADSR — MusyX hardware layer: loads a voice's envelope settings.
 *
 * `data` is four u16 values: attack time, decay time, sustain level (divided
 * by 4096 into a float) and release time. They go to voice record offsets
 * 32, 34, 36 and 40.
 *
 * ROM: 0x800148F8 (196 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hwSetADSR(s32 index, u32 data);

void pp_hwSetADSR(s32 index, u32 data)
{
    {
        pp_st_u16(LD(g_hw.voice_slots) + (u32)index * 104u + 32 /*AudioSlot.value20*/, pp_ld_u16(data + 0 * 2u));
        pp_st_u16(LD(g_hw.voice_slots) + (u32)index * 104u + 34 /*AudioSlot.value22*/, pp_ld_u16(data + 1 * 2u));
        pp_st_f32(LD(g_hw.voice_slots) + (u32)index * 104u + 36 /*AudioSlot.value24*/, (f32)((f32)(u32)pp_ld_u16(data + 2 * 2u) * (1.0 / 4096.0)));
        pp_st_u16(LD(g_hw.voice_slots) + (u32)index * 104u + 40 /*AudioSlot.release_count*/, pp_ld_u16(data + 3 * 2u));
    }
}

PPRet pp_thunk_hwSetADSR(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwSetADSR((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hwSetADSR = { "hwSetADSR", 0x800148F8u, "ii", 'v', 32, pp_thunk_hwSetADSR, 'g' };
