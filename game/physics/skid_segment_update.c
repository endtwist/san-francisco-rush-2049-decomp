/*
 * skid_segment_update — begins a new skid-mark segment for a wheel.
 *
 * Allocates an effect object from the pool at 0x80155220 (when the pool is
 * full it frees the object farthest from the camera and takes its place),
 * gives it a 4-vertex display-list primitive in the mark colour (alpha 192),
 * runs skid_quad_init on the slot, then seeds the segment: start = current
 * position, quad corners = right edge then left edge, and sets the record
 * from the quad. Returns without effect if no primitive can be allocated. The
 * static helpers skid_quad_init and skid_mark_alloc are local copies of that
 * code.
 *
 * ROM: 0x800AFB38 (540 bytes)
 */
#include "pp_rt.h"

static void pp_skid_quad_init(u32 slot, s16 player, u32 wheel, u32 color);
static u32 pp_skid_mark_alloc(u32 color);
void pp_skid_segment_update(u32 ns, s16 slot, u32 tire, u32 color);

static /* skid_quad_init @ 0x800AF8C0 */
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

static /* skid_mark_alloc @ 0x800AFB30 */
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

/* save_validate @ 0x800AFB38 */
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

PPRet pp_thunk_skid_segment_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_skid_segment_update(a[0].v.i, (s16)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_skid_segment_update = { "skid_segment_update", 0x800AFB38u, "iiii", 'v', 32, pp_thunk_skid_segment_update, 'g' };
