/*
 * UpdateBlit — copies a blit record into its draw slot.
 *
 * Applies the blit's fields to the slot at 0x80140BF0 + 32 * index: image, position and size (via the slot setter), crop bounds, state,
 * colour and mode, the secondary flag (byte +25), and the enabled bit, which is set when the blit's name is -1. Called after every change
 * to a HUD blit.
 *
 * ROM: 0x80094EC8 (192 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "records.h"

static void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12);
void pp_UpdateBlit(u32 spr);

static
void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12)
{
    {
        u32 r = 0x80140BF0u + index * 32u;
        STR(battle_rules_x, r, tex, w4);
        STR(battle_rules_x, r, pal, w0);
        STR(battle_rules_x, r, model, (u16)h8);
        pp_st_u16(r + 10 /*.halfA*/, (u16)hA);
        pp_st_u16(r + 12 /*.halfC*/, (u16)hC);
        pp_st_u16(r + 16 /*.half10*/, (u16)h10);
        pp_st_u16(r + 18 /*.half12*/, (u16)h12);
    }
}

void pp_UpdateBlit(u32 spr)
{
    {
        pp_Input_InitPadHandlers(pp_ld_u16(spr + 52 /*.index*/), pp_ld_u16(spr + 12 /*.unkC*/), pp_ld_u32(spr + 8 /*.unk8*/), pp_ld_u32(spr + 4 /*.unk4*/), (u32)pp_ld_s16(spr + 14 /*.unkE*/), (u32)pp_ld_s16(spr + 16 /*.unk10*/), (u32)pp_ld_s16(spr + 20 /*.unk14*/), (u32)pp_ld_s16(spr + 22 /*.unk16*/));
        blit_slot_crop_set((s32)pp_ld_u16(spr + 52 /*.index*/), (s32)pp_ld_s16(spr + 28 /*.unk1C*/), (s32)pp_ld_s16(spr + 30 /*.unk1E*/), (s32)pp_ld_s16(spr + 32 /*.unk20*/), (s32)pp_ld_s16(spr + 34 /*.unk22*/));
        blit_slot_data_set((s32)pp_ld_u16(spr + 52 /*.index*/), (s32)pp_ld_s8(spr + 26 /*.unk1A*/), (s32)pp_ld_u8(spr + 24 /*.unk18*/), pp_ld_u16(spr + 18 /*.unk12*/));
        blit_slot_flip_flag_set((s32)pp_ld_u16(spr + 52 /*.index*/), (s32)pp_ld_u8(spr + 25 /*.unk19*/));
        blit_slot_callback_flag_set((s32)pp_ld_u16(spr + 52 /*.index*/), pp_ld_s32(spr + 0 /*.unk0*/) == -1);
    }
}

PPRet pp_thunk_UpdateBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_UpdateBlit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_UpdateBlit = { "UpdateBlit", 0x80094EC8u, "i", 'v', 32, pp_thunk_UpdateBlit, 'g' };
