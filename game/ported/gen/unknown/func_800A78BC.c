/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A78BC
 *   ROM addr : 0x800A78BC   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A78BC.c (byte-matched; lock src/blob/func_800A78BC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A78BC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A78BC(s32 active, u32 vertices, u16 parameter, u32 color, u16 flags, s32 indexed);

/* func_800A78BC @ 0x800A78BC: mechanically ported by port.py */
u32 pp_func_800A78BC(s32 active, u32 vertices, u16 parameter, u32 color, u16 flags, s32 indexed)
{
    {
        s32 i;
        u32 record;
        for ((i = (s32)(0)); (i < pp_ld_s32(0x801613B4u)); (i++))
            {
                if ((!pp_ld_s16(((0x8015B268u + (u32)(i) * 88u) + 0 /*Record88.active*/))))
                    break;
            }
        if ((i >= 200))
            return ((u32)(0));
        (record = (u32)((0x8015B268u + (u32)(i) * 88u)));
        if ((i >= pp_ld_s32(0x801613B4u)))
            pp_st_s32(0x801613B4u, (i + 1));
        if ((pp_ld_s32(0x8014269Cu) < pp_ld_s32(0x801613B4u)))
            pp_st_s32(0x8014269Cu, pp_ld_s32(0x801613B4u));
        pp_st_u16((record + 2 /*Record88.flags*/), flags);
        if (indexed)
            {
                ({ u32 _t1 = (record + 2 /*Record88.flags*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) | (s32)(1024))); });
                pp_st_u16((record + 4 /*Record88.parameter*/), parameter);
            }
        pp_call_v(0x8008C074u, "iiiiiii", "func_8008C074", 7, pp_ai((u32)(record)), pp_ai((u32)(active)), pp_ai((u32)(vertices)), pp_ai((u32)(parameter)), pp_ai((u32)(color)), pp_ai((u32)(((u16)(0)))), pp_ai((u32)(indexed)));
        return record;
    }
}

PPRet pp_thunk_func_800A78BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A78BC((s32)a[0].v.i, (u32)a[1].v.i, (u16)a[2].v.i, (u32)a[3].v.i, (u16)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A78BC = { "func_800A78BC", 0x800A78BCu, "iiiiii", 'i', 32, pp_thunk_func_800A78BC, 'g' };
