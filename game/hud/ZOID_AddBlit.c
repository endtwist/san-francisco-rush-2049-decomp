/*
 * ZOID_AddBlit — finds a free draw slot and fills it.
 *
 * Searches the slot table (0x80140BF0, 32 bytes each, count 0x801613AC) for the first slot whose state is 2 (free); returns -1 when the
 * index reaches 200. Otherwise it writes the arguments (image, texture, resource ids, width and height) into the slot, sets colour 255,
 * the bounds to the full size, clears state and flags, raises the count and the high-water mark (0x8013C234) when needed, and returns
 * the slot index.
 *
 * ROM: 0x800A79F4 (240 bytes)
 */
#include "pp_rt.h"

s32 pp_ZOID_AddBlit(s16 arg0, u32 arg1, u32 arg2, s16 arg3, s32 arg4, s32 arg5, s32 arg6);

s32 pp_ZOID_AddBlit(s16 arg0, u32 arg1, u32 arg2, s16 arg3, s32 arg4, s32 arg5, s32 arg6)
{
    {
        u32 temp_a0;
        u32 var_a0;
        s16 new_var;
        s32 temp_t9;
        s32 var_v0;
        s32 var_v1;
        var_v0 = pp_ld_s32(0x801613ACu);
        var_v1 = 0;
        if (pp_ld_s32(0x801613ACu) > 0)
            {
                var_a0 = 0x80140BF0u;
loop_2:
                if ((s8)pp_ld_u8(var_a0 + 22 /*PadConfig_s.unk16*/) != 2)
                    {
                        var_v1 = var_v1 + 1;
                        var_a0 = var_a0 + 1 * 32u;
                        if (var_v1 < var_v0)
                            {
                                goto loop_2;
                            }
                    }
            }
        new_var = (s16)arg6;
        if (var_v1 >= 200)
            {
                return -1;
            }
        temp_a0 = 0x80140BF0u + (u32)var_v1 * 32u;
        pp_st_s16(temp_a0 + 8 /*PadConfig_s.unk8*/, arg0);
        if (var_v1 >= pp_ld_s32(0x801613ACu))
            {
                temp_t9 = var_v0 + 1;
                pp_st_s32(0x801613ACu, temp_t9);
                var_v0 = temp_t9;
            }
        if (pp_ld_s32(0x8013C234u) < var_v0)
            {
                pp_st_s32(0x8013C234u, var_v0);
            }
        pp_st_u32(temp_a0 + 4 /*PadConfig_s.unk4*/, arg1);
        pp_st_u32(temp_a0 + 0 /*PadConfig_s.unk0*/, arg2);
        pp_st_s16(temp_a0 + 8 /*PadConfig_s.unk8*/, arg0);
        pp_st_s16(temp_a0 + 10 /*PadConfig_s.unkA*/, arg3);
        pp_st_s16(temp_a0 + 14 /*PadConfig_s.unkE*/, 0);
        pp_st_u8(temp_a0 + 20 /*PadConfig_s.unk14*/, 255);
        pp_st_s16(temp_a0 + 24 /*PadConfig_s.unk18*/, 0);
        pp_st_s16(temp_a0 + 26 /*PadConfig_s.unk1A*/, 0);
        pp_st_s16(temp_a0 + 28 /*PadConfig_s.unk1C*/, (s16)(arg6 - 1));
        pp_st_s16(temp_a0 + 30 /*PadConfig_s.unk1E*/, (s16)(arg5 - 1));
        pp_st_u8(temp_a0 + 22 /*PadConfig_s.unk16*/, 0);
        pp_st_u8(temp_a0 + 21 /*PadConfig_s.unk15*/, 0);
        pp_st_s16(temp_a0 + 16 /*PadConfig_s.unk10*/, (s16)arg5);
        pp_st_s16(temp_a0 + 18 /*PadConfig_s.unk12*/, new_var);
        pp_st_s16(temp_a0 + 12 /*PadConfig_s.unkC*/, (s16)arg4);
        return var_v1;
    }
}

PPRet pp_thunk_ZOID_AddBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_ZOID_AddBlit((s16)a[0].v.i, a[1].v.i, a[2].v.i, (s16)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_ZOID_AddBlit = { "ZOID_AddBlit", 0x800A79F4u, "iiiiiii", 'i', 32, pp_thunk_ZOID_AddBlit, 'g' };
