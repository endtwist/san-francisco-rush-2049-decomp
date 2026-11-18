/*
 * UpdateActiveObjects — runs the callbacks of the active object list.
 *
 * The list is the pointer array at 0x80149450 (count at 0x80149788). Each
 * object whose callback (+40) is set and whose first word is not -1 is called
 * with the object as its argument. When the callback returns 0 the object is
 * removed with RemoveBlit and the same list index is examined again.
 *
 * ROM: 0x800F733C (192 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_UpdateActiveObjects(void);

/* UpdateActiveObjects @ 0x800F733C */
void pp_UpdateActiveObjects(void)
{
    {
        u32 temp_v0;
        u32 var_s1;
        u32 var_v1;
        s32 var_s0;
        u32 new_var;
        if (LD(g_hud.blit_active_count) > 0)
            {
                var_s1 = 0x80149450u;
loop_2:
                var_s0 = pp_ld_s32(var_s1);
                temp_v0 = (u32)pp_ld_s32((u32)(var_s0 + 40));
                new_var = temp_v0;
                if (new_var != 0 && pp_ld_s32((u32)(var_s0 + 0)) != -1 && 0 == (s32)pp_call_i(temp_v0, "i", "indirect", 1, pp_ai((u32)var_s0)))
                    {
                        RemoveBlit(var_s0);
                        var_s1 -= 1 * 4u;
                        var_v1 = 0x80149450u + (u32)LD(g_hud.blit_active_count) * 4u;
                    }
                else
                    {
                        ;
                    }
                goto dummy_label_90098;
dummy_label_90098:
                ;
                if (LD(g_hud.blit_active_count) != 0)
                    {
                    }
                ;
                var_s1 += 1 * 4u;
                if (var_s1 < 0x80149450u + (u32)LD(g_hud.blit_active_count) * 4u)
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
