/*
 * lang_res_swap — re-points a language resource slot from one id to another.
 *
 * If no slot holds resource arg1 yet, finds the slot holding arg0. After
 * waiting for the graphics task count (0x8002EB70) to reach zero, it
 * clears the slot (0x80156D38 + slot * 20), sets its type to arg1 and
 * reloads it with res_slot_type_init and res_load. Does nothing when arg1
 * is already loaded or arg0 has no slot.
 *
 * ROM: 0x800A501C (240 bytes)
 */
#include "pp_rt.h"

void pp_lang_res_swap(s32 arg0, s32 arg1);

void pp_lang_res_swap(s32 arg0, s32 arg1)
{
    {
        s32 v;
        u32 r;
        if ((s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)arg1), pp_ai((u32)(s8)-1)) < 0)
            {
                v = (s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)arg0), pp_ai((u32)(s8)-1));
                if (v >= 0)
                    {
                        if (pp_ld_s16(0x8002EB70u) != 0)
                            {
                                do
                                    {
                                        pp_spin();   /* ROM: lh / bnel self on the gfx-task count, ended by the scheduler thread */
                                    }
                                while (pp_ld_s16(0x8002EB70u) != 0);
                            }
                        pp_call_v(0x80096288u, "iii", "res_debug_hook", 3, pp_ai((u32)v), pp_ai(1), pp_ai(1));
                        r = 0x80156D38u + (u32)v * 20u;
                        pp_st_s8(r + 0 /*ResSlot.f0*/, 0);
                        pp_st_s8(r + 1 /*ResSlot.loaded*/, 0);
                        pp_st_u8(r + 6 /*ResSlot.type*/, (u8)arg1);
                        pp_st_s8(r + 4 /*ResSlot.f4*/, 0);
                        pp_call_v(0x800972C4u, "i", "res_slot_type_init", 1, pp_ai((u32)v));
                        pp_call_v(0x80097164u, "i", "res_load", 1, pp_ai((u32)v));
                    }
            }
    }
}

PPRet pp_thunk_lang_res_swap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_res_swap((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_lang_res_swap = { "lang_res_swap", 0x800A501Cu, "ii", 'v', 32, pp_thunk_lang_res_swap, 'g' };
