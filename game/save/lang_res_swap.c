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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_lang_res_swap(s32 arg0, s32 arg1);

void pp_lang_res_swap(s32 arg0, s32 arg1)
{
    {
        s32 v;
        u32 r;
        if (res_slot_find(arg1, (s8)-1) < 0)
            {
                v = res_slot_find(arg0, (s8)-1);
                if (v >= 0)
                    {
                        if (LD(taskcount) != 0)
                            {
                                do
                                    {
                                        pp_spin();   /* ROM: lh / bnel self on the gfx-task count, ended by the scheduler thread */
                                    }
                                while (LD(taskcount) != 0);
                            }
                        res_debug_hook(v, 1, 1);
                        r = 0x80156D38u + (u32)v * 20u;
                        pp_st_s8(r + 0 /*ResSlot.f0*/, 0);
                        STR(track_17812, r, loaded, 0);
                        STR(track_17812, r, type, (u8)arg1);
                        pp_st_s8(r + 4 /*ResSlot.f4*/, 0);
                        res_slot_type_init(v);
                        res_load(v);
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
