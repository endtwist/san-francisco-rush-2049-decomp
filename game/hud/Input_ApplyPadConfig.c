/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Input_ApplyPadConfig
 *   ROM addr : 0x80094EC8   size: 192 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_pad_config/group.c (byte-matched; lock src/blob/groups/frontier_pad_config/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/Input_ApplyPadConfig.c (see docs/058). */
#include "pp_rt.h"

static void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12);
void pp_Input_ApplyPadConfig(u32 spr);

static /* Input_InitPadHandlers @ 0x80094E88: mechanically ported by port.py */
void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12)
{
    {
        u32 r = (u32)((0x80140BF0u + (u32)(index) * 32u));
        pp_st_u32((r + 4 /*.word4*/), w4);
        pp_st_u32((r + 0 /*.word0*/), w0);
        pp_st_u16((r + 8 /*.half8*/), ((u16)(h8)));
        pp_st_u16((r + 10 /*.halfA*/), ((u16)(hA)));
        pp_st_u16((r + 12 /*.halfC*/), ((u16)(hC)));
        pp_st_u16((r + 16 /*.half10*/), ((u16)(h10)));
        pp_st_u16((r + 18 /*.half12*/), ((u16)(h12)));
    }
}

/* Input_ApplyPadConfig @ 0x80094EC8: mechanically ported by port.py */
void pp_Input_ApplyPadConfig(u32 spr)
{
    {
        pp_Input_InitPadHandlers(((u32)(pp_ld_u16((spr + 52 /*.index*/)))), ((u32)(pp_ld_u16((spr + 12 /*.unkC*/)))), pp_ld_u32((spr + 8 /*.unk8*/)), pp_ld_u32((spr + 4 /*.unk4*/)), ((u32)(pp_ld_s16((spr + 14 /*.unkE*/)))), ((u32)(pp_ld_s16((spr + 16 /*.unk10*/)))), ((u32)(pp_ld_s16((spr + 20 /*.unk14*/)))), ((u32)(pp_ld_s16((spr + 22 /*.unk16*/)))));
        pp_call_v(0x80094E00u, "iiiii", "Input_SetAnalogBounds", 5, pp_ai((u32)(((s32)(pp_ld_u16((spr + 52 /*.index*/)))))), pp_ai((u32)(((s32)(pp_ld_s16((spr + 28 /*.unk1C*/)))))), pp_ai((u32)(((s32)(pp_ld_s16((spr + 30 /*.unk1E*/)))))), pp_ai((u32)(((s32)(pp_ld_s16((spr + 32 /*.unk20*/)))))), pp_ai((u32)(((s32)(pp_ld_s16((spr + 34 /*.unk22*/)))))));
        pp_call_v(0x80094DB0u, "iiii", "input_status_update", 4, pp_ai((u32)(((s32)(pp_ld_u16((spr + 52 /*.index*/)))))), pp_ai((u32)(((s32)(pp_ld_s8((spr + 26 /*.unk1A*/)))))), pp_ai((u32)(((s32)(pp_ld_u8((spr + 24 /*.unk18*/)))))), pp_ai((u32)(pp_ld_u16((spr + 18 /*.unk12*/)))));
        pp_call_v(0x80094D68u, "ii", "Input_SetPadSecondaryFlag", 2, pp_ai((u32)(((s32)(pp_ld_u16((spr + 52 /*.index*/)))))), pp_ai((u32)(((s32)(pp_ld_u8((spr + 25 /*.unk19*/)))))));
        pp_call_v(0x80094D20u, "ii", "Input_SetPadEnabledFlag", 2, pp_ai((u32)(((s32)(pp_ld_u16((spr + 52 /*.index*/)))))), pp_ai((u32)((pp_ld_s32((spr + 0 /*.unk0*/)) == (-1)))));
    }
}

PPRet pp_thunk_Input_ApplyPadConfig(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_ApplyPadConfig((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_Input_ApplyPadConfig = { "Input_ApplyPadConfig", 0x80094EC8u, "i", 'v', 32, pp_thunk_Input_ApplyPadConfig, 'g' };
