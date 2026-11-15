/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800A79F4
 *   ROM addr : 0x800A79F4   size: 240 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near-miss/func_800A79F4/base.c:func_800A79F4 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800A79F4.c. */
#include "pp_rt.h"

s32 pp_func_800A79F4(s16 arg0, u32 arg1, u32 arg2, s16 arg3, s32 arg4, s32 arg5, s32 arg6);

/* func_800A79F4 @ 0x800A79F4: mechanically ported by port.py */
s32 pp_func_800A79F4(s16 arg0, u32 arg1, u32 arg2, s16 arg3, s32 arg4, s32 arg5, s32 arg6)
{
    {
        u32 temp_a0;
        u32 var_a0;
        s16 new_var;
        s32 temp_t9;
        s32 var_v0;
        s32 var_v1;
        (var_v0 = (s32)(pp_ld_s32(0x801613ACu)));
        (var_v1 = (s32)(0));
        if ((pp_ld_s32(0x801613ACu) > 0))
            {
                (var_a0 = (u32)(0x80140BF0u));
loop_2:
                if ((((s32)((((s8)(pp_ld_u8((var_a0 + 22 /*PadConfig_s.unk16*/))))))) != 2))
                    {
                        (var_v1 = (s32)((s32)var_v1 + (s32)(1)));
                        (var_a0 = (u32)(((u32)(var_a0) + (u32)(1) * 32u)));
                        if ((var_v1 < var_v0))
                            {
                                goto loop_2;
                            }
                    }
            }
        (new_var = (s16)(((s16)(arg6))));
        if ((var_v1 >= 200))
            {
                return (-1);
            }
        (temp_a0 = (u32)(((0x80140BF0u) + (u32)(var_v1) * 32u)));
        pp_st_s16((temp_a0 + 8 /*PadConfig_s.unk8*/), arg0);
        if ((var_v1 >= pp_ld_s32(0x801613ACu)))
            {
                (temp_t9 = (s32)((var_v0 + 1)));
                pp_st_s32(0x801613ACu, temp_t9);
                (var_v0 = (s32)(temp_t9));
            }
        if ((pp_ld_s32(0x8013C234u) < var_v0))
            {
                pp_st_s32(0x8013C234u, var_v0);
            }
        pp_st_u32((temp_a0 + 4 /*PadConfig_s.unk4*/), arg1);
        pp_st_u32((temp_a0 + 0 /*PadConfig_s.unk0*/), arg2);
        pp_st_s16((temp_a0 + 8 /*PadConfig_s.unk8*/), arg0);
        pp_st_s16((temp_a0 + 10 /*PadConfig_s.unkA*/), arg3);
        pp_st_s16((temp_a0 + 14 /*PadConfig_s.unkE*/), ((s16)(0)));
        pp_st_u8((temp_a0 + 20 /*PadConfig_s.unk14*/), ((u8)(255)));
        pp_st_s16((temp_a0 + 24 /*PadConfig_s.unk18*/), ((s16)(0)));
        pp_st_s16((temp_a0 + 26 /*PadConfig_s.unk1A*/), ((s16)(0)));
        pp_st_s16((temp_a0 + 28 /*PadConfig_s.unk1C*/), ((s16)((arg6 - 1))));
        pp_st_s16((temp_a0 + 30 /*PadConfig_s.unk1E*/), ((s16)((arg5 - 1))));
        pp_st_u8((temp_a0 + 22 /*PadConfig_s.unk16*/), ((u8)(0)));
        pp_st_u8((temp_a0 + 21 /*PadConfig_s.unk15*/), ((u8)(0)));
        pp_st_s16((temp_a0 + 16 /*PadConfig_s.unk10*/), ((s16)(arg5)));
        pp_st_s16((temp_a0 + 18 /*PadConfig_s.unk12*/), new_var);
        pp_st_s16((temp_a0 + 12 /*PadConfig_s.unkC*/), ((s16)(arg4)));
        return var_v1;
    }
}

PPRet pp_thunk_func_800A79F4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A79F4((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s16)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A79F4 = { "func_800A79F4", 0x800A79F4u, "iiiiiii", 'i', 32, pp_thunk_func_800A79F4, 'g' };
