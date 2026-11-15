/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : net_session_update
 *   ROM addr : 0x800F34D8   size: 3568 bytes   image: game (0x80086A50)
 *   subsystem: multiplayer
 *   source   : SFRush2049-decomp/src/blob/net_session_update.c (byte-matched; lock src/blob/net_session_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/net_session_update.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_800D50E4(u32 seed);
static u16 pp_irand(u16 max);
void pp_net_session_update(void);

static /* func_800D50E4 @ 0x800D50E4: mechanically ported by port.py */
s32 pp_func_800D50E4(u32 seed)
{
    {
        pp_st_u32(seed, ((pp_ld_u32(seed) * ((u32)(1103515245))) + ((u32)(12345))));
        return ((s32)((((pp_ld_u32(seed) >> 16)) & ((u32)(32767)))));
    }
}

static /* irand @ 0x00000000: mechanically ported by port.py */
u16 pp_irand(u16 max)
{
    {
        return ((u16)(pp_rem_u32(((u32)(pp_func_800D50E4(0x80154658u))), ((u32)(((((s32)(max)) + 1)))))));
    }
}

/* net_session_update @ 0x800F34D8: mechanically ported by port.py */
void pp_net_session_update(void)
{
    PP_FRAME(_fp, 32);
    {
        s32 n;
        s32 i;
        s32 k;
        s32 j;
        s32 r;
        s32 cnt;
        s32 m;
        s32 x;
        u32 v;
        u32 info;
        (v = (u32)(pp_ld_u32(pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.a*/))) + 44 /*.s*/)))));
        (info = (u32)((v + 1780 /*.info*/)));
        pp_st_u32(0x80154658u, pp_ld_u32((info + 12 /*.seed*/)));
        (n = (s32)(pp_ld_s32((0x80111784u + (u32)(pp_ld_s8((info + 8 /*.mode*/))) * 4u))));
        if (((((s32)(pp_ld_s8(0x80156994u))) == 0) && (n >= 5)))
            (n = (s32)(5));
        if ((((s32)(pp_ld_s8((info + 8 /*.mode*/)))) == 3))
            pp_st_s8(0x80154640u, ((s8)((n * 4))));
        else
            pp_st_s8(0x80154640u, ((s8)((n * 2))));
        pp_st_s8(0x80154628u, ((s8)((((((s32)(pp_ld_s8((info + 9 /*.lim*/)))) < (((s32)(pp_ld_s8(0x80154640u))) - 1))) ? ((s32)(pp_ld_s8((info + 9 /*.lim*/)))) : (((s32)(pp_ld_s8(0x80154640u))) - 1)))));
        for ((i = (s32)(0)); (i < n); (i++))
            pp_st_u8((0x80154FD0u + (u32)(i) * 1u), ((u8)(0)));
        (cnt = (s32)((6 - ((s32)(pp_ld_s16(0x8014A108u))))));
        for ((i = (s32)(0)); (i < cnt); (i++))
            {
again:
                pp_st_u8(((0x80154450u + (u32)((i + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 0 /*.id*/), ((u8)(pp_irand(((u16)(54))))));
                for ((j = (s32)(0)); (j < i); (j++))
                    if ((((s32)(pp_ld_u8(((0x80154450u + (u32)((i + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 0 /*.id*/)))) == ((s32)(pp_ld_u8(((0x80154450u + (u32)((j + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 0 /*.id*/))))))
                        goto again;
            }
        for ((i = (s32)(0)); (i < cnt); (i++))
            pp_st_s32(((_fp + 0) + (u32)(i) * 4u), i);
        for ((i = (s32)(0)); (i < cnt); (i++))
            {
                do
                    {
                        (k = (s32)(((s32)(pp_irand(((u16)((cnt - 1))))))));
                    }
                while ((i == k));
                ({ u32 _t1 = ((_fp + 0) + (u32)(i) * 4u); pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) ^ (s32)(pp_ld_s32(((_fp + 0) + (u32)(k) * 4u))))); });
                ({ u32 _t2 = ((_fp + 0) + (u32)(k) * 4u); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) ^ (s32)(pp_ld_s32(((_fp + 0) + (u32)(i) * 4u))))); });
                ({ u32 _t3 = ((_fp + 0) + (u32)(i) * 4u); pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) ^ (s32)(pp_ld_s32(((_fp + 0) + (u32)(k) * 4u))))); });
            }
        for ((i = (s32)(0)); (i < cnt); (i++))
            for ((k = (s32)(0)); (k != 12); (k++))
                pp_st_s16((((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(k) * 2u), ((s16)(pp_ld_s32(((0x801117C4u + (u32)(i) * 48u) + (u32)(k) * 4u)))));
        for ((k = (s32)(0)); (k < 12); (k++))
            {
                do
                    {
                        (x = (s32)(((s32)(pp_irand(((u16)(11)))))));
                    }
                while ((k == x));
                for ((i = (s32)(0)); (i < cnt); (i++))
                    {
                        ({ u32 _t4 = (((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(k) * 2u); pp_st_s16(_t4, (s16)((s32)pp_ld_s16(_t4) ^ (s32)(((s32)(pp_ld_s16((((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(x) * 2u))))))); });
                        ({ u32 _t5 = (((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(x) * 2u); pp_st_s16(_t5, (s16)((s32)pp_ld_s16(_t5) ^ (s32)(((s32)(pp_ld_s16((((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(k) * 2u))))))); });
                        ({ u32 _t6 = (((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(k) * 2u); pp_st_s16(_t6, (s16)((s32)pp_ld_s16(_t6) ^ (s32)(((s32)(pp_ld_s16((((0x80154450u + (u32)((pp_ld_s32(((_fp + 0) + (u32)(i) * 4u)) + ((s32)(pp_ld_s16(0x8014A108u))))) * 76u) + 52 /*.skill*/) + (u32)(x) * 2u))))))); });
                    }
            }
        for ((i = (s32)(0)); (i <= ((s32)(pp_ld_s8(0x80154628u)))); (i++))
            {
                if ((((s32)(pp_ld_s8((info + 8 /*.mode*/)))) == 3))
                    {
                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/), ((u8)(pp_irand(((u16)((n - 1)))))));
                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 1 /*.b*/), ((u8)(((u16)(((pp_func_800D50E4(0x80154658u) & 1)))))));
                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 2 /*.c*/), ((u8)(pp_irand(((u16)(1))))));
                        if ((i != 0))
                            {
                                (k = (s32)(0));
                                while (((((((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/)))) == ((s32)(pp_ld_u8(((0x801543D8u + (u32)((i - 1)) * 5u) + 0 /*.a*/))))) && (k < n))) || (((s32)(pp_ld_u8((0x80154FD0u + (u32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/))) * 1u)))) == 4)))
                                    {
                                        ({ u32 _t7 = ((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/); u8 _o = pp_ld_u8(_t7); u8 _n = (u8)(_o + 1); pp_st_u8(_t7, _n); _o; });
                                        if ((((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/)))) >= n))
                                            pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/), ((u8)(0)));
                                        (k++);
                                    }
                                for (; ; )
                                    {
                                        for ((k = (s32)(0)); (k < i); (k++))
                                            {
                                                if ((((((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/)))) == ((s32)(pp_ld_u8(((0x801543D8u + (u32)(k) * 5u) + 0 /*.a*/))))) && (((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 1 /*.b*/)))) == ((s32)(pp_ld_u8(((0x801543D8u + (u32)(k) * 5u) + 1 /*.b*/)))))) && (((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 2 /*.c*/)))) == ((s32)(pp_ld_u8(((0x801543D8u + (u32)(k) * 5u) + 2 /*.c*/)))))))
                                                    {
                                                        (r = (s32)((((((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 1 /*.b*/)))) | ((((s32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 2 /*.c*/)))) << 1)))) + 1)));
                                                        (r = (s32)(pp_rem_s32(r, 4)));
                                                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 1 /*.b*/), ((u8)((r & 1))));
                                                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 2 /*.c*/), ((u8)((((r >> 1)) & 1))));
                                                        break;
                                                    }
                                            }
                                        if ((k == i))
                                            break;
                                    }
                            }
                        ({ u32 _t8 = (0x80154FD0u + (u32)(pp_ld_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/))) * 1u); u8 _o = pp_ld_u8(_t8); u8 _n = (u8)(_o + 1); pp_st_u8(_t8, _n); _o; });
                    }
                else
                    {
                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 0 /*.a*/), ((u8)(pp_rem_s32(i, n))));
                        pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 1 /*.b*/), ((u8)((i >= n))));
                    }
                (r = (s32)(((s32)(pp_irand(pp_ld_u16(((0x80111794u + (u32)(pp_ld_s8((info + 8 /*.mode*/))) * 4u) + 2 /*.lo*/)))))));
                pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 3 /*.d*/), ((u8)(((r < 4) ? 0 : ((r < 7) ? 1 : ((r < 9) ? 2 : 3))))));
                pp_st_u8(((0x801543D8u + (u32)(i) * 5u) + 4 /*.e*/), ((u8)(pp_irand(pp_ld_u16(((0x801117A4u + (u32)(pp_ld_s8((info + 8 /*.mode*/))) * 4u) + 2 /*.lo*/))))));
            }
        (m = (s32)((6 - (((((s32)(pp_ld_s16(0x8014A108u))) == 1) ? 0 : 2)))));
        for ((i = (s32)(0)); (i < m); (i++))
            {
                pp_st_u16(((0x80154450u + (u32)(i) * 76u) + 2 /*.h2*/), ((u16)((((s32)(pp_ld_u8((info + 6 /*.flag6*/)))) ? ((s32)(pp_ld_u16(((0x80155148u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 1 /*.b1*/))) * 12u) + (u32)(i) * 2u)))) : 0))));
                for ((j = (s32)(0)); (j < ((s32)(pp_ld_s8((info + 9 /*.lim*/))))); (j++))
                    {
                        if ((((s32)(pp_ld_u8((info + 6 /*.flag6*/)))) && (j < ((s32)(pp_ld_u8((0x80155140u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 1 /*.b1*/))) * 1u)))))))
                            {
                                pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 4 /*.b4*/) + (u32)(j) * 1u), ((u8)(6)));
                                pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 28 /*.b28*/) + (u32)(j) * 1u), ((u8)(0)));
                            }
                        else
                            {
                                pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 4 /*.b4*/) + (u32)(j) * 1u), ((u8)(0)));
                                for (((r = (s32)(0)), (x = (s32)((j * 3)))); (r < 3); ((r++), (x++)))
                                    ({ u32 _t9 = (((0x80154450u + (u32)(i) * 76u) + 4 /*.b4*/) + (u32)(j) * 1u); pp_st_u8(_t9, (u8)((s32)pp_ld_u8(_t9) | (s32)((((((((s32)(pp_ld_u8(((info + 20 /*.bits*/) + (u32)(((i * 9) + ((x >> 3)))) * 1u)))) >> ((((x & 7))) & 31))) & 1)) << ((r) & 31))))); });
                                pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 28 /*.b28*/) + (u32)(j) * 1u), ((u8)(pp_ld_s32((0x8011176Cu + (u32)(pp_ld_u8((((0x80154450u + (u32)(i) * 76u) + 4 /*.b4*/) + (u32)(j) * 1u))) * 4u)))));
                                ({ u32 _t10 = ((0x80154450u + (u32)(i) * 76u) + 2 /*.h2*/); pp_st_u16(_t10, (u16)((s32)pp_ld_u16(_t10) + (s32)(((s32)(pp_ld_u8((((0x80154450u + (u32)(i) * 76u) + 28 /*.b28*/) + (u32)(j) * 1u))))))); });
                            }
                    }
                for (; (j < ((s32)(pp_ld_s8(0x80154640u)))); (j++))
                    {
                        pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 4 /*.b4*/) + (u32)(j) * 1u), ((u8)(6)));
                        pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 28 /*.b28*/) + (u32)(j) * 1u), ((u8)(0)));
                    }
            }
        for (; (i < 6); (i++))
            {
                pp_st_u16(((0x80154450u + (u32)(i) * 76u) + 2 /*.h2*/), ((u16)(0)));
                for ((j = (s32)(0)); (j < ((s32)(pp_ld_s8(0x80154640u)))); (j++))
                    {
                        pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 4 /*.b4*/) + (u32)(j) * 1u), ((u8)(6)));
                        pp_st_u8((((0x80154450u + (u32)(i) * 76u) + 28 /*.b28*/) + (u32)(j) * 1u), ((u8)(0)));
                    }
            }
        for ((i = (s32)(0)); (i < 6); (i++))
            pp_st_s32(((_fp + 0) + (u32)(i) * 4u), i);
        for ((i = (s32)(0)); (i < 5); (i++))
            for ((k = (s32)((i + 1))); (k < 6); (k++))
                if ((((s32)(pp_ld_u16(((0x80154450u + (u32)(pp_ld_s32(((_fp + 0) + (u32)(i) * 4u))) * 76u) + 2 /*.h2*/)))) < ((s32)(pp_ld_u16(((0x80154450u + (u32)(pp_ld_s32(((_fp + 0) + (u32)(k) * 4u))) * 76u) + 2 /*.h2*/))))))
                    {
                        ({ u32 _t11 = ((_fp + 0) + (u32)(i) * 4u); pp_st_s32(_t11, (s32)((s32)pp_ld_s32(_t11) ^ (s32)(pp_ld_s32(((_fp + 0) + (u32)(k) * 4u))))); });
                        ({ u32 _t12 = ((_fp + 0) + (u32)(k) * 4u); pp_st_s32(_t12, (s32)((s32)pp_ld_s32(_t12) ^ (s32)(pp_ld_s32(((_fp + 0) + (u32)(i) * 4u))))); });
                        ({ u32 _t13 = ((_fp + 0) + (u32)(i) * 4u); pp_st_s32(_t13, (s32)((s32)pp_ld_s32(_t13) ^ (s32)(pp_ld_s32(((_fp + 0) + (u32)(k) * 4u))))); });
                    }
        for ((i = (s32)(0)); (i < 6); (i++))
            pp_st_u8(((0x80154450u + (u32)(pp_ld_s32(((_fp + 0) + (u32)(i) * 4u))) * 76u) + 1 /*.b1*/), ((u8)(i)));
    }
}

PPRet pp_thunk_net_session_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_net_session_update();
    return r;
}
const PPPortInfo pp_info_net_session_update = { "net_session_update", 0x800F34D8u, "", 'v', 32, pp_thunk_net_session_update, 'g' };
