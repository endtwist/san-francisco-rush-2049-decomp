/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : InitMaxPath
 *   ROM addr : 0x800A1244   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/overlay_loader.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/InitMaxPath.c (see docs/058). */
#include "pp_rt.h"

static void pp_PrevMaxPath(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom);
void pp_InitMaxPath(void);

/* NOTE: string "Extra": 2 copies in the image; the retail code of InitMaxPath addresses 0x80123860 */

static /* PrevMaxPath @ 0x800A11E4: mechanically ported by port.py */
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

/* InitMaxPath @ 0x800A1244: mechanically ported by port.py */
void pp_InitMaxPath(void)
{
    {
        pp_PrevMaxPath(((u32)(2151195648u)), 0x80123860u, ((u32)(2151396224u)), 0x8039B440u, 0x00BE4C70u, 0x80394F70u, 0x8011ED04u, pp_ld_u32(0x8002B024u));
    }
}

PPRet pp_thunk_InitMaxPath(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_InitMaxPath();
    return r;
}
const PPPortInfo pp_info_InitMaxPath = { "InitMaxPath", 0x800A1244u, "", 'v', 32, pp_thunk_InitMaxPath, 'g' };
