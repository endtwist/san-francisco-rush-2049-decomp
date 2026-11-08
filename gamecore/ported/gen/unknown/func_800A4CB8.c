/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A4CB8
 *   ROM addr : 0x800A4CB8   size: 408 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A4CB8.c (byte-matched; lock src/blob/func_800A4CB8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A4CB8.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800A370C(u32 list);
static void pp_list_init(u32 list, s8 indirect, s8 doubly);
void pp_func_800A4CB8(s32 count);

static /* func_800A370C @ 0x800A370C: mechanically ported by port.py */
void pp_func_800A370C(u32 list)
{
    {
        pp_st_u32((list + 8 /*List.head*/), ((u32)(0)));
        pp_st_u32((list + 12 /*List.tail*/), ((u32)(0)));
        pp_st_u32((list + 4 /*List.count*/), ((u32)(0)));
    }
}

static /* list_init @ 0x00000000: mechanically ported by port.py */
void pp_list_init(u32 list, s8 indirect, s8 doubly)
{
    {
        pp_st_u8((list + 0 /*List.indirect*/), ((u8)(indirect)));
        pp_st_u8((list + 1 /*List.doubly*/), ((u8)(doubly)));
        pp_func_800A370C(list);
    }
}

/* func_800A4CB8 @ 0x800A4CB8: mechanically ported by port.py */
void pp_func_800A4CB8(s32 count)
{
    {
        s32 i;
        s32 n;
        pp_list_init(0x80146160u, ((s8)(0)), ((s8)(1)));
        if ((count == 0))
            {
            }
        pp_st_s32(0x801460F4u, count);
        pp_list_init(0x80146138u, ((s8)(0)), ((s8)(1)));
        pp_st_u32(0x80144C48u, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(((s32)((((u32)(pp_ld_s32(0x801460F4u))) * 24u)))))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x80144C48u))))), pp_ai((u32)(0)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(pp_ld_u32(0x80144C48u))))), pp_ai((u32)(0)), pp_ai((u32)((((u32)(pp_ld_s32(0x801460F4u))) * 24u))));
        (n = (s32)((count * 3)));
        pp_st_u32(0x80146100u, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(((s32)((((u32)(n)) * 32u)))))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x80146100u))))), pp_ai((u32)(0)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(pp_ld_u32(0x80146100u))))), pp_ai((u32)(0)), pp_ai((u32)((((u32)(n)) * 32u))));
        for ((i = (s32)(0)); (i < n); (i++))
            {
                pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80146138u)), pp_ai((u32)(((pp_ld_u32(0x80146100u) + (u32)(i) * 32u) + 0 /*.link*/))), pp_ai((u32)(pp_ld_u32((0x80146138u + 8 /*List.head*/)))));
            }
        pp_st_s32(0x80144DB8u, count);
        for ((i = (s32)(0)); (i < 5); (i++))
            {
                pp_st_s32((0x801460C8u + (u32)(i) * 4u), 0);
            }
        pp_st_s8(0x8011028Cu, ((s8)(0)));
        pp_st_s8(0x80110284u, ((s8)(1)));
    }
}

PPRet pp_thunk_func_800A4CB8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A4CB8((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A4CB8 = { "func_800A4CB8", 0x800A4CB8u, "i", 'v', 32, pp_thunk_func_800A4CB8, 'g' };
