/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A8174
 *   ROM addr : 0x800A8174   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A8174.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A8174(u32 s);

/* func_800A8174 @ 0x800A8174: mechanically ported by port.py */
void pp_func_800A8174(u32 s)
{
    {
        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > 8))
            {
                {
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t1 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                    }
                    ;
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t2 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                    }
                    ;
                }
                ;
            }
        else
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > 0))
                {
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t3 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o + 1); pp_st_s32(_t3, _n); _o; })) * 1u), (((u8)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/))))));
                    }
                    ;
                }
        pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)(0)));
        pp_st_s32((s + 5796 /*internal_state.bi_valid*/), 0);
    }
}

PPRet pp_thunk_func_800A8174(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A8174((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A8174 = { "func_800A8174", 0x800A8174u, "i", 'v', 32, pp_thunk_func_800A8174, 'g' };
