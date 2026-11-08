/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : save_slot_valid
 *   ROM addr : 0x800AF5E0   size: 176 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/save_slot_valid.c (byte-matched; lock src/blob/save_slot_valid.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/save_slot_valid.c (see docs/058). */
#include "pp_rt.h"

void pp_save_slot_valid(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

/* save_slot_valid @ 0x800AF5E0: mechanically ported by port.py */
void pp_save_slot_valid(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic)
{
    {
        u32 owner;
        if ((dynamic != 0))
            {
                (owner = (u32)(pp_call_i(0x800A7D6Cu, "", "func_800A7D6C", 0)));
            }
        else
            if ((((s32)(col)) == (-1)))
                {
                    (owner = (u32)(((u32)(0x8011418Cu))));
                    (flags = (s32)((s32)flags | (s32)(128)));
                }
            else
                {
                    (owner = (u32)(((u32)(pp_ld_u32((0x803B9AA0u + (u32)(((pp_div_s32(((s32)(row)), 13) * 12) + ((s32)(col)))) * 4u))))));
                }
        ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(id)), pp_ai((u32)(owner)), pp_ai((u32)(parent)), pp_ai((u32)((((((((s32)(layer)) << 8)) ^ 3840)) | flags)))));
    }
}

PPRet pp_thunk_save_slot_valid(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_save_slot_valid((s32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_save_slot_valid = { "save_slot_valid", 0x800AF5E0u, "iiiiiii", 'v', 32, pp_thunk_save_slot_valid, 'g' };
