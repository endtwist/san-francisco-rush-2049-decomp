/*
 * synth_volume_curve — MusyX synth: maps a 16.16 volume through a curve.
 *
 * Curve id 0 leaves it unchanged; otherwise the curve (pp_dataGetCurve()) is a
 * 128-entry byte table and the volume is linearly interpolated between the
 * entries around it.
 *
 * ROM: 0x8002321C (136 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_dataGetCurve(u16 key);

u32 pp_synth_volume_curve(u32 volume, u16 curve);

/* Maps a 16.16 volume through the curve `curve` (128 bytes of a sound group, looked up by dataGetCurve): linear between table[high] and
 * table[high + 1], table[127] from there on. Curve 0 or an unknown curve leaves the volume as it is. */
u32 pp_synth_volume_curve(u32 volume, u16 curve)
{
    const u8 *table;
    u32 high;
    u32 low;
    u32 difference;
    if (curve != 0) {
        if ((table = mxr_from((u32)pp_dataGetCurve(curve))) != NULL) {
            high = volume >> 16;
            low = volume & 65535;
            if (high < 127) {
                difference = low * (u32)(table[high + 1] - table[high]);
                volume = difference + (u32)(table[high] << 16);
            } else {
                volume = (u32)(table[high] << 16);
            }
        }
    }
    return volume;
}

PPRet pp_thunk_synth_volume_curve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_volume_curve(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_volume_curve = { "synth_volume_curve", 0x8002321Cu, "ii", 'i', 32, pp_thunk_synth_volume_curve, 'g' };
