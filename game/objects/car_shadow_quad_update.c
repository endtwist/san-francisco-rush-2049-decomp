/*
 * car_shadow_quad_update — per-frame update of the car's ground quad.
 *
 * Visual record callback (v = record, op = 0 frees it: the polygon record at
 * 0x8015B268 + 88 * objnum is released). Otherwise the quad is hidden (flag
 * 0x8000 set) when the wheel air distances (+1900 of the 2056-byte car state)
 * differ by more than 20, when the car's disabled byte (+863) is set, or in
 * related states. If it is shown, the four corners start at the car's tyre
 * positions lowered by the air distance (clamped at 0) plus a margin up to 2,
 * are stretched by a per-body-type scale table (0x8011F914, 16 bytes per body
 * type, type 13 when car flag 16 is set), and are passed to poly_record_set.
 * The alpha at 0x8011AD8F is 255 minus the mean air distance times 8 (clamped
 * to 20..255), at most 192. The car's player bit in the record flags is
 * cleared or set according to the car state bytes at +860 and +861.
 *
 * ROM: 0x8008D120 (1424 bytes)
 */
#include "pp_rt.h"

void pp_car_shadow_quad_update(u32 v, s16 op);

/* car_shadow_quad_update @ 0x8008D120 */
void pp_car_shadow_quad_update(u32 v, s16 op)
{
    PP_FRAME(_fp, 112);
    {
        f32 d1;
        f32 d2;
        f32 d3;
        f32 d4;
        s32 pad1;
        u32 poly;
        s16 i;
        s16 whl;
        s32 xlu;
        u32 car = 0x80152818u + (u32)pp_ld_s16(v + 8 /*Visual.slot*/) * 952u;
        u32 m = 0x8014A250u + (u32)pp_ld_s16(v + 8 /*Visual.slot*/) * 2056u;
        f32 wscale;
        f32 fscale;
        f32 bscale;
        f32 len;
        f32 offset;
        s32 body;
        u32 scale;
        if (op == 0)
            {
                if (pp_ld_s16(v + 6 /*Visual.objnum*/) >= 0)
                    {
                        pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai(0x8015B268u + (u32)pp_ld_s16(v + 6 /*Visual.objnum*/) * 88u));
                    }
                pp_st_u32(v + 20 /*Visual.func*/, 0);
                pp_st_s16(v + 6 /*Visual.objnum*/, -1);
                return;
            }
        d1 = pp_ld_f32(m + 1900 /*.airdist*/ + 3 * 4u) - pp_ld_f32(m + 1900 /*.airdist*/ + 1 * 4u);
        offset = pp_ld_f32(m + 1900 /*.airdist*/ + 2 * 4u) - pp_ld_f32(m + 1900 /*.airdist*/ + 0 * 4u);
        fscale = pp_ld_f32(m + 1900 /*.airdist*/ + 1 * 4u) - pp_ld_f32(m + 1900 /*.airdist*/ + 0 * 4u);
        bscale = pp_ld_f32(m + 1900 /*.airdist*/ + 3 * 4u) - pp_ld_f32(m + 1900 /*.airdist*/ + 2 * 4u);
        if (fabsf(d1) > (f32)20 || fabsf(offset) > (f32)20 || fabsf(fscale) > (f32)20 || fabsf(bscale) > (f32)20 || pp_ld_s8(car + 863 /*.unk35F*/) != 0 || pp_ld_s16(m + 1732 /*.moving_state*/) > -1 || (pp_ld_u32(car + 232 /*.flags*/) & 8) || pp_ld_s8(0x80140418u) != 0 || pp_ld_s8(m + 2015 /*.hide_car*/))
            {
                poly = 0x8015B268u + (u32)pp_ld_s16(v + 6 /*Visual.objnum*/) * 88u;
                pp_st_u16(poly + 2 /*.flags*/, (u16)(pp_ld_u16(poly + 2 /*.flags*/) | 32768));
                return;
            }
        for (d1 = (f32)(i = 0); i < 4; i++)
            {
                d1 = d1 + pp_st_f32(_fp + 96 + (u32)i * 4u, pp_ld_f32(m + 1900 /*.airdist*/ + (u32)i * 4u));
                if (pp_ld_f32(_fp + 96 + (u32)i * 4u) < 0.0f)
                    {
                        pp_st_f32(_fp + 96 + (u32)i * 4u, 0.0f);
                    }
            }
        d1 = d1 * 0.25f;
        for (i = 0; i < 4; i++)
            {
                whl = (s16)(i < 2 ? (s32)i : 5 - i);
                offset = pp_ld_f32(_fp + 96 + (u32)whl * 4u) > 1.0e1f ? 2.0f : pp_ld_f32(_fp + 96 + (u32)whl * 4u) * 0.1f + 1.0f;
                pp_st_f32(_fp + 48 + (u32)i * 12u + 0 * 4u, pp_ld_f32(car + 116 /*.dr_tirepos*/ + (u32)whl * 12u + 0 * 4u));
                pp_st_f32(_fp + 48 + (u32)i * 12u + 1 * 4u, (pp_ld_f32(car + 116 /*.dr_tirepos*/ + (u32)whl * 12u + 1 * 4u) - pp_ld_f32(_fp + 96 + (u32)whl * 4u)) + offset);
                pp_st_f32(_fp + 48 + (u32)i * 12u + 2 * 4u, pp_ld_f32(car + 116 /*.dr_tirepos*/ + (u32)whl * 12u + 2 * 4u));
            }
        if (pp_ld_u32(car + 232 /*.flags*/) & 16)
            {
                body = 13;
            }
        else
            {
                body = pp_ld_u8(m + 8 /*.body_type*/);
            }
        scale = 0x8011F914u + (u32)body * 16u;
        fscale = pp_ld_f32(scale + 0 * 4u);
        bscale = pp_ld_f32(scale + 1 * 4u);
        for (i = 0; i < 3; i++)
            {
                len = pp_ld_f32(_fp + 48 + 0 * 12u + (u32)i * 4u) - pp_ld_f32(_fp + 48 + 1 * 12u + (u32)i * 4u);
                pp_st_f32(_fp + 48 + 0 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 0 * 12u + (u32)i * 4u) + len * fscale);
                pp_st_f32(_fp + 48 + 1 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 1 * 12u + (u32)i * 4u) - len * fscale);
                len = pp_ld_f32(_fp + 48 + 3 * 12u + (u32)i * 4u) - pp_ld_f32(_fp + 48 + 2 * 12u + (u32)i * 4u);
                pp_st_f32(_fp + 48 + 3 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 3 * 12u + (u32)i * 4u) + len * bscale);
                pp_st_f32(_fp + 48 + 2 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 2 * 12u + (u32)i * 4u) - len * bscale);
            }
        fscale = pp_ld_f32(scale + 2 * 4u);
        bscale = pp_ld_f32(scale + 3 * 4u);
        for (i = 0; i < 3; i++)
            {
                len = pp_ld_f32(_fp + 48 + 0 * 12u + (u32)i * 4u) - pp_ld_f32(_fp + 48 + 3 * 12u + (u32)i * 4u);
                pp_st_f32(_fp + 48 + 0 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 0 * 12u + (u32)i * 4u) + len * fscale);
                pp_st_f32(_fp + 48 + 3 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 3 * 12u + (u32)i * 4u) - len * bscale);
                len = pp_ld_f32(_fp + 48 + 1 * 12u + (u32)i * 4u) - pp_ld_f32(_fp + 48 + 2 * 12u + (u32)i * 4u);
                pp_st_f32(_fp + 48 + 1 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 1 * 12u + (u32)i * 4u) + len * fscale);
                pp_st_f32(_fp + 48 + 2 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + 2 * 12u + (u32)i * 4u) - len * bscale);
            }
        ({ u32 _t10 = 0x8015B268u + (u32)pp_ld_s16(v + 6 /*Visual.objnum*/) * 88u + 2 /*.flags*/; pp_st_u16(_t10, (u16)(pp_ld_u16(_t10) & 32767)); });
        pp_st_u8(0x8011AD8Cu + 3 * 1u, pp_f2i_u8(255.0f - (d1 * 8.0f < 2.0e1f ? 2.0e1f : (d1 * 8.0f > 255.0f ? 255.0f : d1 * 8.0f))));
        if (pp_ld_u8(0x8011AD8Cu + 3 * 1u) > 192)
            {
                pp_st_u8(0x8011AD8Cu + 3 * 1u, 192);
            }
        i = pp_ld_s8(car + 860 /*.unk35C*/);
        if (i >= 0 && (pp_ld_s8(car + 861 /*.unk35D*/) == 0 || pp_ld_s8(car + 861 /*.unk35D*/) == 1))
            {
                poly = 0x8015B268u + (u32)pp_ld_s16(v + 6 /*Visual.objnum*/) * 88u;
                i = (s16)~(1 << i);
                pp_st_u16(poly + 2 /*.flags*/, (u16)(i & pp_ld_u16(poly + 2 /*.flags*/)));
            }
        else
            {
                ({ u32 _t11 = 0x8015B268u + (u32)pp_ld_s16(v + 6 /*Visual.objnum*/) * 88u + 2 /*.flags*/; pp_st_u16(_t11, (u16)(pp_ld_u16(_t11) | 15)); });
            }
        if (scale == 0)
            ;
        pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(0x8015B268u + (u32)pp_ld_s16(v + 6 /*Visual.objnum*/) * 88u), pp_ai(4), pp_ai(_fp + 48), pp_ai(0), pp_ai(0x8011AD8Cu), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_car_shadow_quad_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_shadow_quad_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_shadow_quad_update = { "car_shadow_quad_update", 0x8008D120u, "ii", 'v', 32, pp_thunk_car_shadow_quad_update, 'g' };
