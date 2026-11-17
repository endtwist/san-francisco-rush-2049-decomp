/*
 * s3d_fx_params_set — MusyX 3D sound: applies an emitter's computed values
 * to its voice.
 *
 * Sets the voice's volume (vol * 127, multiplied by the fade-in value while
 * fading in), pan ((1 + xPan) * 64), surround pan ((1 - zPan) * 64) and
 * doppler (doppler * 8192), each clamped to 7 or 14 bits. yPan is unused.
 *
 * ROM: 0x8001CCDC (936 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_s3d_fx_params_set(u32 em, f32 vol, f32 xPan, f32 yPan, f32 zPan, f32 doppler);

void pp_s3d_fx_params_set(u32 em, f32 vol, f32 xPan, f32 yPan, f32 zPan, f32 doppler)
{
    {
        u32 identifier;
        identifier = pp_ld_u32(em + 52 /*Emitter.identifier34*/);
        if (pp_ld_u32(em + 8 /*Emitter.flags08*/) & 1048576)
            {
                synth_fx_set_volume(identifier, (u8)s3d_clamp_7bit((u8)pp_f2i_u32((pp_ld_f32(em + 64 /*Emitter.fade40*/) * vol) * 127.0f)));
            }
        else
            {
                synth_fx_set_volume(identifier, (u8)s3d_clamp_7bit((u8)pp_f2i_u32(vol * 127.0f)));
            }
        synth_fx_set_pan(identifier, (u8)s3d_clamp_7bit((u8)pp_f2i_u32((1.0f + xPan) * 64.0f)));
        synth_fx_set_span(identifier, (u8)s3d_clamp_7bit((u8)pp_f2i_u32((1.0f - zPan) * 64.0f)));
        synth_fx_set_doppler(identifier, (u16)s3d_clamp_14bit(pp_f2i_u32(doppler * 8192.0f)));
    }
}

PPRet pp_thunk_s3d_fx_params_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_fx_params_set(a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f);
    return r;
}
const PPPortInfo pp_info_s3d_fx_params_set = { "s3d_fx_params_set", 0x8001CCDCu, "ifffff", 'v', 32, pp_thunk_s3d_fx_params_set, 'g' };
