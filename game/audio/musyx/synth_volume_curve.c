/*
 * synth_volume_curve — MusyX synth: maps a 16.16 volume through a curve.
 *
 * Curve id 0 leaves it unchanged; otherwise the curve (dataGetCurve()) is a
 * 128-entry byte table and the volume is linearly interpolated between the
 * entries around it.
 *
 * ROM: 0x8002321C (136 bytes)
 */
#include "pp_rt.h"

u32 pp_synth_volume_curve(u32 volume, u16 curve);

u32 pp_synth_volume_curve(u32 volume, u16 curve)
{
    {
        u32 table;
        u32 high;
        u32 low;
        u32 difference;
        if (curve != 0)
            {
                if ((table = pp_call_i(0x80016E68u, "i", "dataGetCurve", 1, pp_ai(curve))) != 0)
                    {
                        high = volume >> 16;
                        low = volume & 65535;
                        if (high < 127)
                            {
                                difference = low * (u32)(pp_ld_u8(table + (high + 1) * 1u) - pp_ld_u8(table + high * 1u));
                                volume = difference + (u32)(pp_ld_u8(table + high * 1u) << 16);
                            }
                        else
                            {
                                volume = (u32)(pp_ld_u8(table + high * 1u) << 16);
                            }
                    }
            }
        return volume;
    }
}

PPRet pp_thunk_synth_volume_curve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_volume_curve(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_volume_curve = { "synth_volume_curve", 0x8002321Cu, "ii", 'i', 32, pp_thunk_synth_volume_curve, 'g' };
