/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : UpdateActiveObjects
 *   ROM addr : 0x800F733C   size: 192 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/UpdateActiveObjects.c (byte-matched; lock src/blob/UpdateActiveObjects.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/UpdateActiveObjects.c (see docs/058). */
#include "pp_rt.h"

void pp_UpdateActiveObjects(void);

/* UpdateActiveObjects @ 0x800F733C: mechanically ported by port.py */
void pp_UpdateActiveObjects(void)
{
    {
        u32 temp_v0;
        u32 var_s1;
        u32 var_v1;
        s32 var_s0;
        u32 new_var;
        if ((pp_ld_s32(0x80149788u) > 0))
            {
                (var_s1 = (u32)(0x80149450u));
loop_2:
                (var_s0 = (s32)(pp_ld_s32(var_s1)));
                (temp_v0 = (u32)(((u32)(pp_ld_s32((((u32)(((var_s0 + 40))))))))));
                (new_var = (u32)(temp_v0));
                if ((((((new_var != ((u32)((((u32)(0))))))) && ((pp_ld_s32((((u32)(((var_s0 + 0)))))) != ((-1)))))) && ((0 == ((s32)pp_call_i((u32)(temp_v0), "i", "indirect", 1, pp_ai((u32)(var_s0))))))))
                    {
                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(var_s0)));
                        (var_s1 -= (u32)(1) * 4u);
                        (var_v1 = (u32)(((0x80149450u) + (u32)(pp_ld_s32(0x80149788u)) * 4u)));
                    }
                else
                    {
                        ;
                    }
                goto dummy_label_90098;
dummy_label_90098:
                ;
                if ((pp_ld_s32(0x80149788u) != 0))
                    {
                    }
                ;
                (var_s1 += (u32)(1) * 4u);
                if (((((u32)(var_s1))) < (((u32)((((0x80149450u) + (u32)(pp_ld_s32(0x80149788u)) * 4u)))))))
                    {
                        goto loop_2;
                    }
            }
    }
}

PPRet pp_thunk_UpdateActiveObjects(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_UpdateActiveObjects();
    return r;
}
const PPPortInfo pp_info_UpdateActiveObjects = { "UpdateActiveObjects", 0x800F733Cu, "", 'v', 32, pp_thunk_UpdateActiveObjects, 'g' };
