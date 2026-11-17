/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_save_options
 *   ROM addr : 0x800CDEEC   size: 768 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/save.c (byte-matched; lock src/blob/groups/menu_save_options/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/menu_save_options.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800A370C(u32 list);
static void pp_func_800A44E8(u32 list, s8 a, s8 b);
void pp_menu_save_options(void);

static /* func_800A370C @ 0x800A370C: mechanically ported by port.py */
void pp_func_800A370C(u32 list)
{
    {
        pp_st_s32(list + 8 /*ListHead.unk8*/, 0);
        pp_st_s32(list + 12 /*ListHead.unkC*/, 0);
        pp_st_s32(list + 4 /*ListHead.unk4*/, 0);
    }
}

static /* func_800A44E8 @ 0x800A44E8: mechanically ported by port.py */
void pp_func_800A44E8(u32 list, s8 a, s8 b)
{
    {
        pp_st_s8(list + 0 /*ListHead.unk0*/, a);
        pp_st_s8(list + 1 /*ListHead.unk1*/, b);
        pp_func_800A370C(list);
    }
}

/* menu_save_options @ 0x800CDEEC: mechanically ported by port.py */
void pp_menu_save_options(void)
{
    {
        s32 i;
        s32 n;
        for (i = 0; i < 4; i++)
            {
                pp_st_u32(0x80146150u + (u32)i * 4u, 0x801391F8u + (u32)i * 48u);
                pp_st_u32(0x801391F8u + (u32)i * 48u + 44 /*SaveSlot.data*/, 0x801392F0u + (u32)i * 4u);
                pp_st_u32(0x801392F0u + (u32)i * 4u, 0x8013A028u + (u32)i * 2064u);
                pp_call_v(0x800CCCCCu, "i", "func_800CCCCC", 1, pp_ai(0x80146150u + (u32)i * 4u));
                (s32)pp_call_i(0x80004990u, "iii", "sprintf", 3, pp_ai(pp_ld_u32(0x80146150u + (u32)i * 4u) + 20 /*SaveSlot.name*/), pp_ai(0x801211B0u), pp_ai((u32)(i + 1)));
                pp_call_v(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + (u32)i * 4u) + 44 /*SaveSlot.data*/)) + 13 /*SaveData.name*/), pp_ai(pp_ld_u32(0x80146150u + (u32)i * 4u) + 20 /*SaveSlot.name*/));
            }
        pp_func_800A44E8(0x8012E6D8u, 1, 1);
        pp_func_800A44E8(0x80152020u, 1, 0);
        if (pp_ld_s8(0x80156994u) == 0)
            {
                pp_st_s8(0x8013FECAu, 1);
            }
        else
            {
                pp_st_s8(0x8013FECAu, 3);
            }
        n = (pp_ld_s8(0x80156994u) ? 12 : 1) * 3;
        pp_st_u32(0x8013FEC4u, pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai(0), pp_ai((u32)(s32)((u32)n * 44u))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai(pp_ld_u32(0x8013FEC4u)), pp_ai(0));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(0x8013FEC4u)), pp_ai(0), pp_ai((u32)n * 44u));
        pp_st_u32(0x8012E6F8u, pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai(0), pp_ai((u32)(s32)((u32)n * 4u))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai(pp_ld_u32(0x8012E6F8u)), pp_ai(0));
        for (i = 0; i < n; i++)
            {
                pp_st_u32(pp_ld_u32(0x8012E6F8u) + (u32)i * 4u, pp_ld_u32(0x8013FEC4u) + (u32)i * 44u);
            }
        pp_st_u8(0x80117428u, 0);
        pp_st_u8(0x80117424u, 1);
    }
}

PPRet pp_thunk_menu_save_options(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_save_options();
    return r;
}
const PPPortInfo pp_info_menu_save_options = { "menu_save_options", 0x800CDEECu, "", 'v', 32, pp_thunk_menu_save_options, 'g' };
