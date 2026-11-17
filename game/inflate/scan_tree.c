/*
 * scan_tree — zlib scan_tree: count code-length run symbols for bl_tree.
 *
 * Scans the code lengths of a literal or distance tree (symbols 0..max_code)
 * and adds to the bit-length tree's frequencies the symbols send_tree will
 * emit: the length itself for short runs, 16 for a repeat of the previous
 * length (3-6 times), 17 for 3-10 zeros and 18 for 11-138 zeros. A
 * sentinel length of 0xFFFF is stored after max_code to end the last run.
 *
 * ROM: 0x800A9710 (688 bytes)
 */
#include "pp_rt.h"

void pp_scan_tree(u32 s, u32 tree, s32 max_code);

void pp_scan_tree(u32 s, u32 tree, s32 max_code)
{
    {
        s32 n;
        s32 prevlen = -1;
        s32 curlen;
        s32 nextlen = pp_ld_u16(tree + 0 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
        s32 count = 0;
        s32 max_count = 7;
        s32 min_count = 4;
        if (nextlen == 0)
            max_count = 138, min_count = 3;
        pp_st_u16(tree + (u32)(max_code + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 65535);
        for (n = 0; n <= max_code; n++)
            {
                curlen = nextlen;
                nextlen = pp_ld_u16(tree + (u32)(n + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                if (++count < max_count && curlen == nextlen)
                    {
                        continue;
                    }
                else
                    if (count < min_count)
                        {
                            ({ u32 _t1 = s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) + count)); });
                        }
                    else
                        if (curlen != 0)
                            {
                                if (curlen != prevlen)
                                    ({ u32 _t2 = s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                                ({ u32 _t3 = s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                            }
                        else
                            if (count <= 10)
                                {
                                    ({ u32 _t4 = s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                                }
                            else
                                {
                                    ({ u32 _t5 = s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
                                }
                count = 0;
                prevlen = curlen;
                if (nextlen == 0)
                    {
                        max_count = 138, min_count = 3;
                    }
                else
                    if (curlen == nextlen)
                        {
                            max_count = 6, min_count = 3;
                        }
                    else
                        {
                            max_count = 7, min_count = 4;
                        }
            }
    }
}

PPRet pp_thunk_scan_tree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scan_tree(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scan_tree = { "scan_tree", 0x800A9710u, "iii", 'v', 32, pp_thunk_scan_tree, 'g' };
