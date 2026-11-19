/*
 * hw_volume_calc — MusyX hardware layer: turns volume, pan, surround pan and
 * aux send into mixer gains.
 *
 * Volume and aux send (7.16 fixed point, at most 0x7F0000) are interpolated
 * in a 128-entry table at 0x8002CA40; pan and surround pan (0x800000 is
 * centre) in the 0x8002CC44 table with a 22-bit fraction. The surround gain
 * is volume times the surround factor; the left and right gains split the
 * remaining volume by pan, with a fixed pair of values at exact centre. The
 * four results are stored as u16 values through `left`, `right`,
 * `span_output` and `aux_output`.
 *
 * ROM: 0x8001E0E0 (864 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_volume_calc(u16 *left, u16 *right, u32 volume, u32 pan, u32 span, u16 *span_output, u32 aux, u16 *aux_output);

/* linear interpolation between two entries of a float table */
static f32 mx_interp(const f32 *table, u32 index, f32 fraction)
{
    return (1.0f - fraction) * table[index + 0] + table[index + 1] * fraction;
}

void pp_hw_volume_calc(u16 *left, u16 *right, u32 volume, u32 pan, u32 span, u16 *span_output, u32 aux, u16 *aux_output)
{
    f32 fraction;
    f32 gain;
    f32 factor;
    f32 scale;
    if (volume > 8323072u) {
        volume = 8323072u;
    }
    fraction = (f32)(volume & 65535u) * (1.0f / 65536.0f);
    gain = mx_interp(snd_pitch_ratio + 256, volume >> 16, fraction);
    fraction = (f32)(span & 4194303u) * (1.0f / 4194304.0f);
    factor = mx_interp(unk_8002CC44, span >> 22, fraction);
    scale = unk_8002D910;
    *span_output = (u16)pp_f2i_s32(((gain * factor) * unk_8002D914) * scale);
    span = 8388608u - span;
    if (span >= 8388608u) {
        span = 8323072u;
    }
    fraction = (f32)(span & 4194303u) * (1.0f / 4194304.0f);
    factor = mx_interp(unk_8002CC44, span >> 22, fraction);
    gain = gain * factor;
    if (pan == 8388608u) {
        *left = (u16)pp_f2i_s32((gain * unk_8002D918) * scale);
        *right = (u16)pp_f2i_s32((gain * unk_8002D91C) * scale);
    } else {
        fraction = (f32)(pan & 4194303u) * (1.0f / 4194304.0f);
        factor = mx_interp(unk_8002CC44, pan >> 22, fraction);
        *left = (u16)pp_f2i_s32((gain * factor) * scale);
        pan = 8388608u - pan;
        if (pan >= 8388608u) {
            pan = 8323072u;
        }
        fraction = (f32)(pan & 4194303u) * (1.0f / 4194304.0f);
        factor = mx_interp(unk_8002CC44, pan >> 22, fraction);
        *right = (u16)pp_f2i_s32((gain * factor) * scale);
    }
    if (aux > 8323072u) {
        aux = 8323072u;
    }
    fraction = (f32)(aux & 65535u) * (1.0f / 65536.0f);
    gain = mx_interp(snd_pitch_ratio + 256, aux >> 16, fraction);
    *aux_output = (u16)pp_f2i_s32((gain * unk_8002D920) * scale);
}

PPRet pp_thunk_hw_volume_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_volume_calc((u16 *)nat_ptr(a[0].v.i), (u16 *)nat_ptr(a[1].v.i), a[2].v.i, a[3].v.i, a[4].v.i, (u16 *)nat_ptr(a[5].v.i), a[6].v.i, (u16 *)nat_ptr(a[7].v.i));
    return r;
}
const PPPortInfo pp_info_hw_volume_calc = { "hw_volume_calc", 0x8001E0E0u, "iiiiiiii", 'v', 32, pp_thunk_hw_volume_calc, 'g' };
