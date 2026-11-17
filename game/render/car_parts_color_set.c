/*
 * car_parts_color_set — gives six scene entries of a car the same colour word.
 *
 * The player's record at 0x80139320 + idx * 64 holds six scene object ids (at
 * +2, +18, +30, +34, +38, +42); the u32 read from val is stored in field +0x3C
 * of each object's entry in the scene table at 0x8012E700.
 *
 * ROM: 0x80092FE0 (188 bytes)
 */
#include "pp_rt.h"

void pp_car_parts_color_set(s16 idx, u32 val);

/* car_parts_color_set @ 0x80092FE0 */
void pp_car_parts_color_set(s16 idx, u32 val)
{
    {
        u32 r = 0x80139320u + (u32)idx * 64u;
        s16 a;
        s16 b;
        s16 c;
        s16 d;
        s16 e;
        s16 f;
        a = pp_ld_s16(r + 2 /*PlayerRec.a*/);
        pp_st_u32(0x8012E700u + (u32)a * 68u + 60 /*ModelSlot.v3C*/, pp_ld_u32(val));
        b = pp_ld_s16(r + 18 /*PlayerRec.b*/);
        pp_st_u32(0x8012E700u + (u32)b * 68u + 60 /*ModelSlot.v3C*/, pp_ld_u32(val));
        c = pp_ld_s16(r + 30 /*PlayerRec.c*/);
        pp_st_u32(0x8012E700u + (u32)c * 68u + 60 /*ModelSlot.v3C*/, pp_ld_u32(val));
        d = pp_ld_s16(r + 34 /*PlayerRec.d*/);
        pp_st_u32(0x8012E700u + (u32)d * 68u + 60 /*ModelSlot.v3C*/, pp_ld_u32(val));
        e = pp_ld_s16(r + 38 /*PlayerRec.e*/);
        pp_st_u32(0x8012E700u + (u32)e * 68u + 60 /*ModelSlot.v3C*/, pp_ld_u32(val));
        f = pp_ld_s16(r + 42 /*PlayerRec.f*/);
        pp_st_u32(0x8012E700u + (u32)f * 68u + 60 /*ModelSlot.v3C*/, pp_ld_u32(val));
    }
}

PPRet pp_thunk_car_parts_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_parts_color_set((s16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_parts_color_set = { "car_parts_color_set", 0x80092FE0u, "ii", 'v', 32, pp_thunk_car_parts_color_set, 'g' };
