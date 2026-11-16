/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mode_byte2_set
 *   ROM addr : 0x800ED7B4   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/group.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/mode_byte2_set.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_80096288(s32 arg0, s32 arg1, s32 arg2);
static u32 pp_slot_value_get(s32 index);
static void pp_sound_update_channel(s32 force);
void pp_mode_byte2_set(s16 a);

static /* func_80096288 @ 0x80096288: mechanically ported by port.py */
void pp_func_80096288(s32 arg0, s32 arg1, s32 arg2)
{
    {
        s32 t;
        if (arg0)
            {
            }
        if (arg1)
            {
            }
        (t = (s32)((!arg2)));
        if ((arg2 != 0))
            {
                if (t)
                    {
                    }
                if (t)
                    {
                    }
            }
        if (t)
            {
            }
        /* if (0) block dropped */
    }
}

static /* slot_value_get @ 0x80096298: mechanically ported by port.py */
u32 pp_slot_value_get(s32 index)
{
    {
        pp_func_80096288(index, 0, 0);
        return pp_ld_u32(((0x80156D38u + (u32)(index) * 20u) + 12 /*ResSlot.data*/));
    }
}

static /* sound_update_channel @ 0x800B3D18: mechanically ported by port.py */
void pp_sound_update_channel(s32 force)
{
    {
        u32 p;
        s32 i;
        (p = (u32)(pp_ld_u32(((u32)(pp_slot_value_get(pp_ld_s32(0x80149780u)))))));
        if ((force || (p != ((u32)(pp_ld_u32(0x801497F0u))))))
            {
                pp_st_u32(0x801497F0u, ((u32)(p)));
                (p += (u32)(16) * 1u);
                pp_st_u32(0x80149800u, ((u32)(p)));
                (p += (u32)((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/)))) * 12)) * 1u);
                if ((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/)))) != 0))
                    {
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))); (i++))
                            {
                                pp_st_u32(((pp_ld_u32(0x80149800u) + (u32)(i) * 12u) + 0 /*.ptr*/), p);
                                (p += (u32)(((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))) * 1u);
                            }
                    }
                for ((i = (s32)(0)); (i < 256); (i++))
                    {
                        pp_st_s16((0x80149878u + (u32)(i) * 2u), ((s16)((-1))));
                    }
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))); (i++))
                    {
                        pp_st_s16((0x80149878u + (u32)(pp_ld_u8(((pp_ld_u32(0x80149800u) + (u32)(i) * 12u) + 4 /*.id*/))) * 2u), ((s16)(i)));
                    }
            }
        if (force)
            {
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/))))); (i++))
                    {
                        pp_st_s32((0x80149820u + (u32)(i) * 4u), (pp_ld_s32(((0x80151AE8u + (u32)(pp_ld_s32(0x801497A4u)) * 8u) + 0 /*.first*/)) + (i * 36)));
                    }
                pp_st_u8(0x80149B60u, pp_ld_u8((pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/)));
                pp_st_u8(0x80149B70u, pp_ld_u8((pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/)));
            }
        pp_st_s32(0x80149B08u, (((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/)))) == 1)) ? 4 : 3));
        pp_st_s32(0x80149B28u, (((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/)))) == 1)) ? 0 : 1));
    }
}

/* mode_byte2_set @ 0x800ED7B4: mechanically ported by port.py */
void pp_mode_byte2_set(s16 a)
{
    {
        if ((((s32)(a)) < 0))
            {
                pp_sound_update_channel(0);
                pp_st_u8(0x80149B60u, pp_ld_u8((pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/)));
            }
        else
            pp_st_u8(0x80149B60u, ((u8)(a)));
    }
}

PPRet pp_thunk_mode_byte2_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mode_byte2_set((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_mode_byte2_set = { "mode_byte2_set", 0x800ED7B4u, "i", 'v', 32, pp_thunk_mode_byte2_set, 'g' };
