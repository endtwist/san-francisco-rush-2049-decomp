/*
 * send_tree — zlib send_tree: write a code-length tree in compressed form.
 *
 * Emits the code lengths of a literal or distance tree (symbols
 * 0..max_code) into the output bit buffer using the bit-length tree's
 * codes, with the same run grouping as scan_tree: short runs as plain
 * lengths, 16 plus 2 extra bits for a repeat of the previous length (3-6),
 * 17 plus 3 extra bits for 3-10 zeros and 18 plus 7 extra bits for 11-138
 * zeros. Each bit write flushes a 16-bit buffer into pending_buf a byte at
 * a time when it overflows.
 *
 * ROM: 0x800A8778 (1556 bytes)
 */
#include "pp_rt.h"

void pp_send_tree(u32 s, u32 tree, s32 max_code);

void pp_send_tree(u32 s, u32 tree, s32 max_code)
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
                            do
                                {
                                    {
                                        s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                            }
                                        else
                                            {
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
                                }
                            while (--count != 0);
                        }
                    else
                        if (curlen != 0)
                            {
                                if (curlen != prevlen)
                                    {
                                        {
                                            s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                                {
                                                    s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                    {
                                                        {
                                                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t8 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t8); s32 _n = _o + 1; pp_st_s32(_t8, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                        }
                                                        ;
                                                        {
                                                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t9 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t9); s32 _n = _o + 1; pp_st_s32(_t9, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                        }
                                                        ;
                                                    }
                                                    ;
                                                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                    pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                                }
                                            else
                                                {
                                                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                    pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                                }
                                        }
                                        ;
                                        count--;
                                    }
                                ;
                                {
                                    s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                    if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                        {
                                            s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                            {
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t14 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t14); s32 _n = _o + 1; pp_st_s32(_t14, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                }
                                                ;
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t15 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t15); s32 _n = _o + 1; pp_st_s32(_t15, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                }
                                                ;
                                            }
                                            ;
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                            pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                        }
                                    else
                                        {
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                            pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                        }
                                }
                                ;
                                {
                                    s32 len = 2;
                                    if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                        {
                                            s32 val = count - 3;
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                            {
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t20 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t20); s32 _n = _o + 1; pp_st_s32(_t20, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                }
                                                ;
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t21 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t21); s32 _n = _o + 1; pp_st_s32(_t21, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                }
                                                ;
                                            }
                                            ;
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                            pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                        }
                                    else
                                        {
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | ((count - 3) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                            pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                        }
                                }
                                ;
                            }
                        else
                            if (count <= 10)
                                {
                                    {
                                        s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t26 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t26); s32 _n = _o + 1; pp_st_s32(_t26, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t27 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t27); s32 _n = _o + 1; pp_st_s32(_t27, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                            }
                                        else
                                            {
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
                                    {
                                        s32 len = 3;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = count - 3;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t32 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t32); s32 _n = _o + 1; pp_st_s32(_t32, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t33 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t33); s32 _n = _o + 1; pp_st_s32(_t33, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                            }
                                        else
                                            {
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | ((count - 3) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
                                }
                            else
                                {
                                    {
                                        s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t38 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t38); s32 _n = _o + 1; pp_st_s32(_t38, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t39 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t39); s32 _n = _o + 1; pp_st_s32(_t39, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                            }
                                        else
                                            {
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
                                    {
                                        s32 len = 7;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = count - 11;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t44 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t44); s32 _n = _o + 1; pp_st_s32(_t44, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t45 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t45); s32 _n = _o + 1; pp_st_s32(_t45, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                                            }
                                        else
                                            {
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | ((count - 11) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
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

PPRet pp_thunk_send_tree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_send_tree(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_send_tree = { "send_tree", 0x800A8778u, "iii", 'v', 32, pp_thunk_send_tree, 'g' };
