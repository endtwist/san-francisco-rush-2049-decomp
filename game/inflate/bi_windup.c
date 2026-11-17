/*
 * bi_windup — flushes the bit buffer to a byte boundary.
 *
 * Library: zlib bi_windup (trees.c). Writes the two bytes of bi_buf when more
 * than 8 bits are valid, one byte when 1-8 are, then clears bi_buf and
 * bi_valid.
 *
 * ROM: 0x800A8174 (136 bytes)
 */
#include "pp_rt.h"

void pp_bi_windup(u32 s);

void pp_bi_windup(u32 s)
{
    {
        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > 8)
            {
                {
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t1 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                    }
                    ;
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                    }
                    ;
                }
                ;
            }
        else
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > 0)
                {
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)pp_ld_u16(s + 5792 /*internal_state.bi_buf*/));
                    }
                    ;
                }
        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, 0);
        pp_st_s32(s + 5796 /*internal_state.bi_valid*/, 0);
    }
}

PPRet pp_thunk_bi_windup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_bi_windup(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_bi_windup = { "bi_windup", 0x800A8174u, "i", 'v', 32, pp_thunk_bi_windup, 'g' };
