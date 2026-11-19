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
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hwSetADSR(s32 index, const u16 *data);

/* data: the four 16-bit values of the envelope description (initial count, decay count, sustain in 1/4096, release count) */
void pp_hwSetADSR(s32 index, const u16 *data)
{
    AudioState *voice = MX_VOICE(index);
    voice->initial_count = data[0];
    voice->decay_count = data[1];
    voice->sustain = (f32)((f32)(u32)data[2] * (1.0 / 4096.0));
    voice->release_count = data[3];
}

PPRet pp_thunk_hwSetADSR(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* the description lives in the caller's frame: two words of the emulated stack, four big-endian halfwords */
    u32 w0 = *nat_cell(a[1].v.i), w1 = *nat_cell(a[1].v.i + 4);
    u16 data[4] = { (u16)(w0 >> 16), (u16)w0, (u16)(w1 >> 16), (u16)w1 };
    pp_hwSetADSR((s32)a[0].v.i, data);
    return r;
}
const PPPortInfo pp_info_hwSetADSR = { "hwSetADSR", 0x800148F8u, "ii", 'v', 32, pp_thunk_hwSetADSR, 'g' };
