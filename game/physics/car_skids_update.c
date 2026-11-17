/*
 * car_skids_update — grows or ends the skid marks of one car's four tyres.
 *
 * Does nothing with three or more human players. For each tyre, "on" means
 * the tyre's bit in the car's wheel flags (record +232), car+1732 == -1,
 * a terrain value other than 8 and a surface whose flag bits 48 are clear.
 * Not marking yet and on: start a new mark (take a node from the skid
 * pool 0x80155220, evicting the one farthest from the camera when it is
 * full, and initialise its quad at the wheel: edges 0.75 of the axle
 * width, lifted by a constant, alpha 192). Marking and on: extend it,
 * starting a new segment once the tyre has moved a unit past the last
 * one. Marking and off: close it with the midpoint. The mark colour comes
 * from 0x8011AD8C for terrain 0 and 0x80117438 otherwise.
 *
 * ROM: 0x800AFD5C (1060 bytes)
 */
#include "pp_rt.h"

static void pp_skid_quad_init(u32 slot, s16 player, u32 wheel, u32 color);
static u32 pp_skid_mark_alloc(u32 color);
static void pp_skid_segment_update(u32 ns, s16 slot, u32 tire, u32 color);
static void pp_skid_tire_update(u32 ns, s16 slot, u32 tire, u32 color);
void pp_car_skids_update(s32 slot);

static
void pp_skid_quad_init(u32 slot, s16 player, u32 wheel, u32 color)
{
    PP_FRAME(_fp, 24);
    {
        u32 m = 0x8014A250u + (u32)player * 2056u;
        u32 obj = pp_ld_u32(slot + 0 /*.obj*/);
        s16 i;
        f32 up;
        f32 wid;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel | 1) * 12u + 0 * 4u) - pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel & 2) * 12u + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel | 1) * 12u + 1 * 4u) - pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel & 2) * 12u + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel | 1) * 12u + 2 * 4u) - pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel & 2) * 12u + 2 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + (pp_ld_f32(m + 1884 /*.wheelHeight*/ + (wheel | 1) * 4u) - pp_ld_f32(m + 1884 /*.wheelHeight*/ + (wheel & 2) * 4u)));
        pp_call_v(0x8008B474u, "ii", "vector_copy_scale", 2, pp_ai(_fp + 0), pp_ai(_fp + 12));
        for (i = 0; i < 3; i++)
            {
                wid = pp_ld_f32(_fp + 12 + (u32)i * 4u) * 0.75f;
                pp_st_f32(slot + 16 /*.pos*/ + (u32)i * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + wheel * 12u + (u32)i * 4u));
                pp_st_f32(slot + 68 /*.left*/ + (u32)i * 4u, pp_ld_f32(slot + 16 /*.pos*/ + (u32)i * 4u) - wid);
                pp_st_f32(slot + 80 /*.right*/ + (u32)i * 4u, pp_ld_f32(slot + 16 /*.pos*/ + (u32)i * 4u) + wid);
            }
        up = pp_ld_f32(0x80123C08u);
        pp_st_f32(slot + 68 /*.left*/ + 1 * 4u, pp_ld_f32(slot + 68 /*.left*/ + 1 * 4u) + up);
        pp_st_f32(slot + 80 /*.right*/ + 1 * 4u, pp_ld_f32(slot + 80 /*.right*/ + 1 * 4u) + up);
        pp_st_f32(obj + 8 /*EffectObj.f8*/, pp_ld_f32(0x8002EB90u + 0 * 4u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 0 * 1u, pp_ld_u8(color + 0 * 1u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 1 * 1u, pp_ld_u8(color + 1 * 1u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 2 * 1u, pp_ld_u8(color + 2 * 1u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 3 * 1u, 192);
        pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(pp_ld_u32(obj + 12 /*EffectObj.dl*/)), pp_ai(4), pp_ai(slot + 44 /*.quad*/), pp_ai(0), pp_ai(obj + 28 /*EffectObj.color*/), pp_ai(0), pp_ai(0));
    }
}

static
u32 pp_skid_mark_alloc(u32 color)
{
    {
        s32 i;
        u32 s;
        u32 fars;
        f32 d;
        f32 dsq;
        f32 fardsq;
        s = pp_call_i(0x8008E3C0u, "i", "obj_pool_alloc", 1, pp_ai(0x80155220u));
        if (s == 0)
            {
                fardsq = -1.0f;
                fars = pp_ld_u32(0x80155220u + 4 * 4u);
                for (s = pp_ld_u32(0x80155220u + 4 * 4u); pp_ld_u32(s + 0 /*EffectObj.next*/); s = pp_ld_u32(s + 0 /*EffectObj.next*/))
                    {
                        for (dsq = 0.0f, i = 0; i < 3; i++)
                            {
                                d = pp_ld_f32(s + 16 /*EffectObj.pos*/ + (u32)i * 4u) - pp_ld_f32(0x80150B70u + 36 /*.pos*/ + (u32)i * 4u);
                                dsq = dsq + d * d;
                            }
                        if (dsq > fardsq)
                            {
                                fardsq = dsq;
                                fars = s;
                            }
                    }
                s = fars;
                pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai(pp_ld_u32(s + 12 /*EffectObj.dl*/)));
                pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80155220u), pp_ai(s));
                s = pp_call_i(0x8008E3C0u, "i", "obj_pool_alloc", 1, pp_ai(0x80155220u));
            }
        pp_st_s32(s + 32 /*EffectObj.f20*/, 0);
        pp_st_u8(s + 28 /*EffectObj.color*/ + 0 * 1u, pp_ld_u8(color + 0 * 1u));
        pp_st_u8(s + 28 /*EffectObj.color*/ + 1 * 1u, pp_ld_u8(color + 1 * 1u));
        pp_st_u8(s + 28 /*EffectObj.color*/ + 2 * 1u, pp_ld_u8(color + 2 * 1u));
        pp_st_u8(s + 28 /*EffectObj.color*/ + 3 * 1u, 192);
        pp_st_u32(s + 12 /*EffectObj.dl*/, pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(4), pp_ai(0x8011AD90u), pp_ai(pp_ld_u16(0x80161378u)), pp_ai(color), pp_ai((u32)(((pp_ld_s32(0x801174B4u) & 256) ? 1 : 15) | 4608)), pp_ai(1)));
        if (pp_ld_u32(s + 12 /*EffectObj.dl*/) == 0)
            {
                pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80155220u), pp_ai(s));
                return 0;
            }
        return s;
    }
}

static
void pp_skid_segment_update(u32 ns, s16 slot, u32 tire, u32 color)
{
    {
        u32 s;
        s = pp_skid_mark_alloc(color);
        if (s == 0)
            {
                return;
            }
        pp_st_u32(ns + 0 /*.obj*/, s);
        pp_st_f32(ns + 28 /*.lenSq*/, 0.0f);
        pp_skid_quad_init(ns, slot, tire, color);
        pp_st_f32(ns + 4 /*.start*/ + 0 * 4u, pp_ld_f32(ns + 16 /*.pos*/ + 0 * 4u));
        pp_st_f32(ns + 4 /*.start*/ + 1 * 4u, pp_ld_f32(ns + 16 /*.pos*/ + 1 * 4u));
        pp_st_f32(ns + 4 /*.start*/ + 2 * 4u, pp_ld_f32(ns + 16 /*.pos*/ + 2 * 4u));
        pp_st_f32(ns + 44 /*.quad*/ + 0 * 4u, pp_ld_f32(ns + 80 /*.right*/ + 0 * 4u));
        pp_st_f32(ns + 44 /*.quad*/ + 1 * 4u, pp_ld_f32(ns + 80 /*.right*/ + 1 * 4u));
        pp_st_f32(ns + 44 /*.quad*/ + 2 * 4u, pp_ld_f32(ns + 80 /*.right*/ + 2 * 4u));
        pp_st_f32(ns + 44 /*.quad*/ + 3 * 4u, pp_ld_f32(ns + 68 /*.left*/ + 0 * 4u));
        pp_st_f32(ns + 44 /*.quad*/ + 4 * 4u, pp_ld_f32(ns + 68 /*.left*/ + 1 * 4u));
        pp_st_f32(ns + 44 /*.quad*/ + 5 * 4u, pp_ld_f32(ns + 68 /*.left*/ + 2 * 4u));
        pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(pp_ld_u32(s + 12 /*EffectObj.dl*/)), pp_ai(4), pp_ai(ns + 44 /*.quad*/), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
    }
}

static
void pp_skid_tire_update(u32 ns, s16 slot, u32 tire, u32 color)
{
    PP_FRAME(_fp, 24);
    {
        f32 lensq;
        f32 len;
        f32 ds;
        f32 invlen;
        pp_skid_quad_init(ns, slot, tire, color);
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(0x80152818u + (u32)slot * 952u + 116 /*.wheelPos*/ + tire * 12u + 0 * 4u) - pp_ld_f32(ns + 4 /*.start*/ + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(0x80152818u + (u32)slot * 952u + 116 /*.wheelPos*/ + tire * 12u + 1 * 4u) - pp_ld_f32(ns + 4 /*.start*/ + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(0x80152818u + (u32)slot * 952u + 116 /*.wheelPos*/ + tire * 12u + 2 * 4u) - pp_ld_f32(ns + 4 /*.start*/ + 2 * 4u));
        lensq = (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u)) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
        if (pp_ld_f32(ns + 28 /*.lenSq*/) > 0.0f)
            {
                len = sqrtf(lensq);
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(ns + 32 /*.dir*/ + 0 * 4u) * len);
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(ns + 32 /*.dir*/ + 1 * 4u) * len);
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(ns + 32 /*.dir*/ + 2 * 4u) * len);
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(ns + 16 /*.pos*/ + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(ns + 16 /*.pos*/ + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(ns + 16 /*.pos*/ + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
                ds = (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u)) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
                if (ds > 1.0f || lensq < pp_ld_f32(ns + 28 /*.lenSq*/))
                    {
                        pp_call_v(0x800AF844u, "i", "segment_midpoint_store", 1, pp_ai(ns));
                        pp_skid_segment_update(ns, slot, tire, color);
                    }
            }
        else
            if (lensq > 0.1f)
                {
                    invlen = 1.0f / sqrtf(lensq);
                    pp_st_f32(ns + 32 /*.dir*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * invlen);
                    pp_st_f32(ns + 32 /*.dir*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * invlen);
                    pp_st_f32(ns + 32 /*.dir*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) * invlen);
                    pp_st_f32(ns + 28 /*.lenSq*/, lensq);
                }
    }
}


void pp_car_skids_update(s32 slot)
{
    {
        s32 i;
        u32 m;
        u32 ns;
        s32 on;
        s32 laston;
        u32 color;
        if (pp_ld_s16(0x8014A108u) >= 3)
            {
                return;
            }
        m = 0x8014A250u + (u32)slot * 2056u;
        ns = 0x80155290u + (u32)slot * 368u;
        for (i = 0; i < 4; i++, ({ u32 _o = ns; ns += 92u; _o; }))
            {
                on = (pp_ld_u32(0x80152818u + (u32)slot * 952u + 232 /*.wheelFlags*/) & pp_ld_u32(0x8011743Cu + (u32)i * 4u)) != 0 && pp_ld_s16(m + 1732 /*.airborne*/ + 0 * 2u) == -1 && pp_ld_u16(m + 1564 /*.terrain*/ + (u32)i * 2u) != 8 && (pp_ld_u16(pp_ld_u32(0x801497F8u) + pp_ld_u16(m + 1440 /*.surface*/ + (u32)i * 2u) * 24u + 2 /*.flags*/) & 48) == 0;
                laston = pp_ld_u32(ns + 0 /*.obj*/) != 0;
                color = pp_ld_u16(m + 1564 /*.terrain*/ + (u32)i * 2u) == 0 ? 0x8011AD8Cu : 0x80117438u;
                if (!laston && on)
                    {
                        pp_skid_segment_update(ns, (s16)slot, (u32)i, color);
                    }
                else
                    if (laston && on)
                        {
                            pp_skid_tire_update(ns, (s16)slot, (u32)i, color);
                        }
                    else
                        if (laston && !on)
                            {
                                pp_call_v(0x800AF844u, "i", "segment_midpoint_store", 1, pp_ai(ns));
                            }
            }
    }
}

PPRet pp_thunk_car_skids_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_skids_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_skids_update = { "car_skids_update", 0x800AFD5Cu, "i", 'v', 32, pp_thunk_car_skids_update, 'g' };
