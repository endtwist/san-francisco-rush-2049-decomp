/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : compress_block
 *   ROM addr : 0x800A8284   size: 1268 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/inflate/compress_block.c (see docs/058). */
#include "pp_rt.h"

void pp_compress_block(u32 s, u32 ltree, u32 dtree);

/* compress_block @ 0x800A8284: mechanically ported by port.py */
void pp_compress_block(u32 s, u32 ltree, u32 dtree)
{
    {
        u32 dist;
        s32 lc;
        u32 lx = 0;
        u32 code;
        s32 extra;
        if (pp_ld_u32(s + 5764 /*internal_state.last_lit*/) != 0)
            do
                {
                    dist = pp_ld_u16(pp_ld_u32(s + 5768 /*internal_state.d_buf*/) + lx * 2u);
                    lc = pp_ld_u8(pp_ld_u32(s + 5756 /*internal_state.l_buf*/) + lx++ * 1u);
                    if (dist == 0)
                        {
                            {
                                s32 len = pp_ld_u16(ltree + (u32)lc * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                    {
                                        s32 val = pp_ld_u16(ltree + (u32)lc * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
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
                                        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(ltree + (u32)lc * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                        pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                    }
                            }
                            ;
                            ;
                        }
                    else
                        {
                            code = pp_ld_u8(0x80152468u + (u32)lc * 1u);
                            {
                                s32 len = pp_ld_u16(ltree + (code + 256 + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                    {
                                        s32 val = pp_ld_u16(ltree + (code + 256 + 1) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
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
                                        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(ltree + (code + 256 + 1) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                        pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                    }
                            }
                            ;
                            extra = pp_ld_s32(0x8011E888u + code * 4u);
                            if (extra != 0)
                                {
                                    lc = lc - pp_ld_s32(0x80152578u + code * 4u);
                                    {
                                        s32 len = extra;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = lc;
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
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (lc << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
                                }
                            dist--;
                            code = (u32)(dist < 256 ? (s32)pp_ld_u8(0x80152260u + dist * 1u) : (s32)pp_ld_u8(0x80152260u + (256 + (dist >> 7)) * 1u));
                            ;
                            {
                                s32 len = pp_ld_u16(dtree + code * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                    {
                                        s32 val = pp_ld_u16(dtree + code * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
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
                                        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(dtree + code * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                        pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                    }
                            }
                            ;
                            extra = pp_ld_s32(0x8011E8FCu + code * 4u);
                            if (extra != 0)
                                {
                                    dist = dist - (u32)pp_ld_s32(0x80152600u + code * 4u);
                                    {
                                        s32 len = extra;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = (s32)dist;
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
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (dist << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                                                pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                                            }
                                    }
                                    ;
                                }
                        }
                    ;
                }
            while (lx < pp_ld_u32(s + 5764 /*internal_state.last_lit*/));
        {
            s32 len = pp_ld_u16(ltree + 256 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = pp_ld_u16(ltree + 256 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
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
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (pp_ld_u16(ltree + 256 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                    pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                }
        }
        ;
        pp_st_s32(s + 5788 /*internal_state.last_eob_len*/, pp_ld_u16(ltree + 256 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/));
    }
}

PPRet pp_thunk_compress_block(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_compress_block(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_compress_block = { "compress_block", 0x800A8284u, "iii", 'v', 32, pp_thunk_compress_block, 'g' };
