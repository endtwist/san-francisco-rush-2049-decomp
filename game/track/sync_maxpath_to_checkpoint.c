/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sync_maxpath_to_checkpoint
 *   ROM addr : 0x800A133C   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/overlay_loader.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sync_maxpath_to_checkpoint.c (see docs/058). */
#include "pp_rt.h"

static void pp_PrevMaxPath(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom);
void pp_sync_maxpath_to_checkpoint(void);

/* NOTE: string "Start": 2 copies in the image; the retail code of sync_maxpath_to_checkpoint addresses 0x80123850 */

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

/* sync_maxpath_to_checkpoint @ 0x800A133C: mechanically ported by port.py */
void pp_sync_maxpath_to_checkpoint(void)
{
    {
        pp_PrevMaxPath(((u32)(2151195648u)), 0x80123850u, ((u32)(2151396224u)), 0x803BAE20u, 0x00BDA100u, 0x803B9A50u, 0x8011ED00u, pp_ld_u32(0x8002B020u));
    }
}

PPRet pp_thunk_sync_maxpath_to_checkpoint(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_maxpath_to_checkpoint();
    return r;
}
const PPPortInfo pp_info_sync_maxpath_to_checkpoint = { "sync_maxpath_to_checkpoint", 0x800A133Cu, "", 'v', 32, pp_thunk_sync_maxpath_to_checkpoint, 'g' };
