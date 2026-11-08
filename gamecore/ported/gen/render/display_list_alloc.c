/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : display_list_alloc
 *   ROM addr : 0x8009638C   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/group.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/display_list_alloc.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_80096288(s32 arg0, s32 arg1, s32 arg2);
void pp_display_list_alloc(s32 index);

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

/* display_list_alloc @ 0x8009638C: mechanically ported by port.py */
void pp_display_list_alloc(s32 index)
{
    {
        u32 slot;
        pp_func_80096288(index, 0, 0);
        (slot = (u32)((0x80156D38u + (u32)(index) * 20u)));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(pp_ld_u32((slot + 12 /*ResSlot.data*/)))), pp_ai((u32)(0)));
        do
            {
                pp_st_u8((slot + 2 /*ResSlot.active*/), ((u8)(1)));
            }
        while (0);
    }
}

PPRet pp_thunk_display_list_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_display_list_alloc((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_display_list_alloc = { "display_list_alloc", 0x8009638Cu, "i", 'v', 32, pp_thunk_display_list_alloc, 'g' };
