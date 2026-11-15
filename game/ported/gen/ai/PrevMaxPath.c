/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : PrevMaxPath
 *   ROM addr : 0x800A11E4   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/overlay_loader.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/PrevMaxPath.c (see docs/058). */
#include "pp_rt.h"

void pp_PrevMaxPath(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom);

/* PrevMaxPath @ 0x800A11E4: mechanically ported by port.py */
void pp_PrevMaxPath(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom)
{
    PP_FRAME(_fp, 8);
    pp_st_u32(_fp + 0, _a_name);
    {
        u32 p;
        if ((((s32)(pp_ld_s8(loaded))) != 0))
            {
                return;
            }
        if (((_fp + 0) == ((u32)(0))))
            {
                return;
            }
        if (dst)
            {
            }
        if (bssEnd)
            {
            }
        if (bssEnd)
            {
            }
        if (bssStart)
            {
            }
        (p = (u32)(pp_call_i(0x800A0FDCu, "ii", "NextMaxPath", 2, pp_ai((u32)(((u32)(dst)))), pp_ai((u32)(((u32)(((s32)((u32)(end) - (u32)(dst)) / 1))))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(p)), pp_ai((u32)(0)));
        pp_call_v(0x800026C0u, "iii", "inflate_decompress", 3, pp_ai((u32)(rom)), pp_ai((u32)(dst)), pp_ai((u32)(1)));
        pp_call_v(0x80008590u, "ii", "bzero", 2, pp_ai((u32)(((u32)(bssStart)))), pp_ai((u32)(((u32)(((s32)((u32)(bssEnd) - (u32)(bssStart)) / 1))))));
        pp_st_s8(loaded, ((s8)(1)));
    }
}

PPRet pp_thunk_PrevMaxPath(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_PrevMaxPath((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (u32)a[5].v.i, (u32)a[6].v.i, (u32)a[7].v.i);
    return r;
}
const PPPortInfo pp_info_PrevMaxPath = { "PrevMaxPath", 0x800A11E4u, "iiiiiiii", 'v', 32, pp_thunk_PrevMaxPath, 'g' };
