/* stmtexpr pass: generated read-modify-write temporaries */
#include "pp_rt.h"

s32 callee(s32 v);

void rmw(s32 i, s32 held, u32 base)
{
    /* load-op-store, value of the store */
    ({ u32 _t3 = 0x80156944u; pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) | (s32)(held))); });
    ({ u32 _t4 = (0x80143A00u + (u32)(i) * 4u); pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) | (u32)(held))); });
    /* post-decrement, value discarded */
    ({ u32 _t1 = ((u32)(0x80111960u)); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o - 1); pp_st_u8(_t1, _n); _o; });
    /* pre-increment form (_n trailer), value discarded */
    ({ u32 _t2 = 0x8004FF20u; u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _n; });
}

s32 rmw_keep(s32 i, u32 p)
{
    s32 r = 0;
    /* value used (post-increment result feeds an expression): keep */
    r += ({ u32 _t1 = 0x80156944u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
    /* address has a load and is used twice: keep (a load would be duplicated) */
    ({ u32 _t2 = pp_ld_u32(p) + 8u; pp_st_s32(_t2, (s32)pp_ld_s32(_t2) | 1); });
    /* operand has a call: keep (the call would move relative to the load) */
    ({ u32 _t3 = 0x80156948u; pp_st_s32(_t3, (s32)pp_ld_s32(_t3) | callee(i)); });
    /* a comment inside: keep */
    ({ u32 _t4 = 0x8015694Cu; /* note */ pp_st_s32(_t4, (s32)pp_ld_s32(_t4) | 2); });
    /* not a generated temporary name: keep */
    ({ u32 addr = 0x80156950u; pp_st_s32(addr, (s32)pp_ld_s32(addr) | 4); });
    return r;
}

void rmw_comments(s32 i)
{
    /* a field comment inside the address is carried over (twice) */
    ({ u32 _t2 = 0x80152818u + (u32)i * 952u + 232 /*.flags*/; pp_st_s32(_t2, pp_ld_s32(_t2) & ~8); });
}
