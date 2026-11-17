/*
 * NewBlit — takes a blit from the pool and sets it up.
 *
 * Returns 0 when 200 blits are in use (count 0x80149788). Otherwise it takes the next pointer from the pool 0x80149450, sets its
 * owner and x, y, clears its animation fields, runs InitBlit, registers a draw slot with ZOID_AddBlit (the slot index goes in
 * the record at +52), runs UpdateBlit and returns the blit.
 *
 * ROM: 0x800B3704 (228 bytes)
 */
#include "pp_rt.h"

u32 pp_NewBlit(u32 owner, s32 x, s32 y);

u32 pp_NewBlit(u32 owner, s32 x, s32 y)
{
    {
        u32 object;
        if (pp_ld_s32(0x80149788u) >= 200)
            return 0;
        object = pp_ld_u32(0x80149450u + (u32)({ u32 _t1 = 0x80149788u; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 4u);
        pp_st_u32(object + 0 /*PoolObject.owner*/, owner);
        pp_st_s16(object + 14 /*PoolObject.x*/, (s16)x);
        pp_st_s16(object + 16 /*PoolObject.y*/, (s16)y);
        pp_st_u8(object + 26 /*PoolObject.field1a*/, 0);
        pp_st_u8(object + 25 /*PoolObject.field19*/, 0);
        pp_st_u8(object + 27 /*PoolObject.active*/, 1);
        pp_st_s32(object + 60 /*PoolObject.field3c*/, 0);
        pp_st_s32(object + 40 /*PoolObject.field28*/, 0);
        pp_st_s32(object + 44 /*PoolObject.field2c*/, -1);
        pp_st_s32(object + 48 /*PoolObject.field30*/, -1);
        pp_st_s32(object + 56 /*PoolObject.field38*/, 0);
        pp_call_v(0x800B362Cu, "i", "InitBlit", 1, pp_ai(object));
        pp_st_s16(object + 52 /*PoolObject.handle*/, (s16)(s32)pp_call_i(0x800A79F4u, "iiiiiii", "ZOID_AddBlit", 7, pp_ai(pp_ld_u16(object + 12 /*PoolObject.resource*/)), pp_ai(0), pp_ai(0), pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)-1), pp_ai((u32)-1)));
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(object));
        return object;
    }
}

PPRet pp_thunk_NewBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_NewBlit(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_NewBlit = { "NewBlit", 0x800B3704u, "iii", 'i', 32, pp_thunk_NewBlit, 'g' };
