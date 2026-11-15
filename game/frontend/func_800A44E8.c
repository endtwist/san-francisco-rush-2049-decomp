/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A44E8
 *   ROM addr : 0x800A44E8   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/save.c (byte-matched; lock src/blob/groups/menu_save_options/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A44E8.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800A370C(u32 list);
void pp_func_800A44E8(u32 list, s8 a, s8 b);

static /* func_800A370C @ 0x800A370C: mechanically ported by port.py */
void pp_func_800A370C(u32 list)
{
    {
        pp_st_s32((list + 8 /*ListHead.unk8*/), 0);
        pp_st_s32((list + 12 /*ListHead.unkC*/), 0);
        pp_st_s32((list + 4 /*ListHead.unk4*/), 0);
    }
}

/* func_800A44E8 @ 0x800A44E8: mechanically ported by port.py */
void pp_func_800A44E8(u32 list, s8 a, s8 b)
{
    {
        pp_st_s8((list + 0 /*ListHead.unk0*/), a);
        pp_st_s8((list + 1 /*ListHead.unk1*/), b);
        pp_func_800A370C(list);
    }
}

PPRet pp_thunk_func_800A44E8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A44E8((u32)a[0].v.i, (s8)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A44E8 = { "func_800A44E8", 0x800A44E8u, "iii", 'v', 32, pp_thunk_func_800A44E8, 'g' };
