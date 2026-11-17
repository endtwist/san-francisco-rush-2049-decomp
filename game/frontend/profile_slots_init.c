/*
 * profile_slots_init — sets up the four profile slots and the pak note tables.
 *
 * For each of four slots links the slot record (0x801391F8, 48 bytes) to its data pointer table and the profile body (0x8013A028 + 2064 * i), runs profile_init, names the slot with a numbered format string and sets the
 * profile name. Then initialises two list heads (0x8012E6D8, 0x80152020), sets 0x8013FECA to 1 or 3 by the expansion pak flag (0x80156994), allocates 44-byte records (3 or 36 of them) and their pointer
 * table (0x8012E6F8) and sets 0x80117424 and 0x80117428.
 *
 * ROM: 0x800CDEEC (768 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void pp_list_head_clear(u32 list);
static void pp_list_head_init(u32 list, s8 a, s8 b);
void pp_profile_slots_init(void);

static
void pp_list_head_clear(u32 list)
{
    {
        pp_st_s32(list + 8 /*ListHead.unk8*/, 0);
        pp_st_s32(list + 12 /*ListHead.unkC*/, 0);
        pp_st_s32(list + 4 /*ListHead.unk4*/, 0);
    }
}

static
void pp_list_head_init(u32 list, s8 a, s8 b)
{
    {
        pp_st_s8(list + 0 /*ListHead.unk0*/, a);
        pp_st_s8(list + 1 /*ListHead.unk1*/, b);
        pp_list_head_clear(list);
    }
}

void pp_profile_slots_init(void)
{
    {
        s32 i;
        s32 n;
        for (i = 0; i < 4; i++)
            {
                pp_st_u32(0x80146150u + (u32)i * 4u, 0x801391F8u + (u32)i * 48u);
                pp_st_u32(0x801391F8u + (u32)i * 48u + 44 /*SaveSlot.data*/, 0x801392F0u + (u32)i * 4u);
                pp_st_u32(0x801392F0u + (u32)i * 4u, 0x8013A028u + (u32)i * 2064u);
                profile_init(0x80146150u + (u32)i * 4u);
                rom_sprintf(pp_ld_u32(0x80146150u + (u32)i * 4u) + 20 /*SaveSlot.name*/, 0x801211B0u, i + 1);
                pp_call_v(0x800A473Cu, "ii", "strcpy", 2, pp_ai(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + (u32)i * 4u) + 44 /*SaveSlot.data*/)) + 13 /*SaveData.name*/), pp_ai(pp_ld_u32(0x80146150u + (u32)i * 4u) + 20 /*SaveSlot.name*/));
            }
        pp_list_head_init(0x8012E6D8u, 1, 1);
        pp_list_head_init(0x80152020u, 1, 0);
        if (pp_ld_s8(0x80156994u) == 0)
            {
                pp_st_s8(0x8013FECAu, 1);
            }
        else
            {
                pp_st_s8(0x8013FECAu, 3);
            }
        n = (pp_ld_s8(0x80156994u) ? 12 : 1) * 3;
        pp_st_u32(0x8013FEC4u, heap_alloc(0, (s32)((u32)n * 44u)));
        heap_block_use_count_adjust(pp_ld_u32(0x8013FEC4u), 0);
        rom_memset(pp_ld_u32(0x8013FEC4u), 0, (u32)n * 44u);
        pp_st_u32(0x8012E6F8u, heap_alloc(0, (s32)((u32)n * 4u)));
        heap_block_use_count_adjust(pp_ld_u32(0x8012E6F8u), 0);
        for (i = 0; i < n; i++)
            {
                pp_st_u32(pp_ld_u32(0x8012E6F8u) + (u32)i * 4u, pp_ld_u32(0x8013FEC4u) + (u32)i * 44u);
            }
        pp_st_u8(0x80117428u, 0);
        pp_st_u8(0x80117424u, 1);
    }
}

PPRet pp_thunk_profile_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_slots_init();
    return r;
}
const PPPortInfo pp_info_profile_slots_init = { "profile_slots_init", 0x800CDEECu, "", 'v', 32, pp_thunk_profile_slots_init, 'g' };
