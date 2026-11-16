/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A9710
 *   ROM addr : 0x800A9710   size: 688 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A9710.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A9710(u32 s, u32 tree, s32 max_code);

/* func_800A9710 @ 0x800A9710: mechanically ported by port.py */
void pp_func_800A9710(u32 s, u32 tree, s32 max_code)
{
    {
        s32 n;
        s32 prevlen = (s32)((-1));
        s32 curlen;
        s32 nextlen = (s32)(((s32)(pp_ld_u16((((tree + (u32)(0) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
        s32 count = (s32)(0);
        s32 max_count = (s32)(7);
        s32 min_count = (s32)(4);
        if ((nextlen == 0))
            ((max_count = (s32)(138)), (min_count = (s32)(3)));
        pp_st_u16((((tree + (u32)((max_code + 1)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(65535)));
        for ((n = (s32)(0)); (n <= max_code); (n++))
            {
                (curlen = (s32)(nextlen));
                (nextlen = (s32)(((s32)(pp_ld_u16((((tree + (u32)((n + 1)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/))))));
                if ((((++count) < max_count) && (curlen == nextlen)))
                    {
                        continue;
                    }
                else
                    if ((count < min_count))
                        {
                            ({ u32 _t1 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) + (s32)(count))); });
                        }
                    else
                        if ((curlen != 0))
                            {
                                if ((curlen != prevlen))
                                    ({ u32 _t2 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                                ({ u32 _t3 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(16) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                            }
                        else
                            if ((count <= 10))
                                {
                                    ({ u32 _t4 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(17) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                                }
                            else
                                {
                                    ({ u32 _t5 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(18) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
                                }
                (count = (s32)(0));
                (prevlen = (s32)(curlen));
                if ((nextlen == 0))
                    {
                        ((max_count = (s32)(138)), (min_count = (s32)(3)));
                    }
                else
                    if ((curlen == nextlen))
                        {
                            ((max_count = (s32)(6)), (min_count = (s32)(3)));
                        }
                    else
                        {
                            ((max_count = (s32)(7)), (min_count = (s32)(4)));
                        }
            }
    }
}

PPRet pp_thunk_func_800A9710(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A9710((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A9710 = { "func_800A9710", 0x800A9710u, "iii", 'v', 32, pp_thunk_func_800A9710, 'g' };
