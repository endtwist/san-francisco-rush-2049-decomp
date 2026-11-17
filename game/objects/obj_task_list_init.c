/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : obj_task_list_init
 *   ROM addr : 0x800B2BDC   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B2BDC.c (byte-matched; lock src/blob/func_800B2BDC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/obj_task_list_init.c (see docs/058). */
#include "pp_rt.h"

void pp_obj_task_list_init(void);

/* obj_task_list_init @ 0x800B2BDC: mechanically ported by port.py */
void pp_obj_task_list_init(void)
{
    {
        s32 i;
        pp_st_u32(0x801392C8u, 0x80138880u);
        for (i = 0; i < 99; i++)
            {
                pp_st_u32(0x80138880u + (u32)i * 24u + 0 /*Node.next*/, 0x80138880u + (u32)(i + 1) * 24u);
                pp_st_s16(0x80138880u + (u32)i * 24u + 6 /*Node.field6*/, -1);
            }
        pp_st_u32(0x80138880u + (u32)i * 24u + 0 /*Node.next*/, 0);
        pp_st_s16(0x80138880u + (u32)i * 24u + 6 /*Node.field6*/, -1);
        pp_st_u32(0x801391F0u, 0);
        pp_st_s16(0x8012E66Cu, 0);
    }
}

PPRet pp_thunk_obj_task_list_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_obj_task_list_init();
    return r;
}
const PPPortInfo pp_info_obj_task_list_init = { "obj_task_list_init", 0x800B2BDCu, "", 'v', 32, pp_thunk_obj_task_list_init, 'g' };
