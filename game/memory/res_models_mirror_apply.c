/*
 * res_models_mirror_apply — flips a slot's model winding to match the mirror flag.
 *
 * If the slot is loaded (byte +3) and its mode byte (+4) differs from the mirror
 * flag at 0x80140A04, it walks every model of the slot (88 bytes each, count
 * and pointer in the table at 0x801161F4) and, for the four parts of each model,
 * traverses the part's display list with the callback at 0x8008AD6C
 * (display_list_traverse), which swaps vertex indices of triangle commands. It
 * then stores the flag as the slot's mode byte.
 *
 * ROM: 0x800965BC (284 bytes)
 */
#include "pp_rt.h"

void pp_res_models_mirror_apply(s32 index);

/* res_models_mirror_apply @ 0x800965BC */
void pp_res_models_mirror_apply(s32 index)
{
    {
        u32 m;
        s32 i;
        s32 j;
        s32 count;
        pp_call_v(0x80096288u, "iii", "res_debug_hook", 3, pp_ai((u32)index), pp_ai(1), pp_ai(1));
        if (pp_ld_s8(0x80156D38u + (u32)index * 20u + 3 /*ResSlot.loaded*/))
            {
                if (pp_ld_u8(0x80156D38u + (u32)index * 20u + 4 /*ResSlot.mode*/) != (pp_ld_s8(0x80140A04u) != 0))
                    {
                        m = pp_ld_u32(0x801161F4u + (u32)index * 8u + 0 /*.models*/);
                        count = pp_ld_s32(0x801161F4u + (u32)index * 8u + 4 /*.count*/);
                        for (i = 0; i < count; i++)
                            {
                                for (j = 0; j < 4; j++)
                                    {
                                        if (pp_ld_u32(m + 24 /*.part*/ + (u32)j * 16u + 8 /*.dl*/))
                                            {
                                                pp_call_v(0x800963E8u, "iiiii", "display_list_traverse", 5, pp_ai(pp_ld_u32(m + 24 /*.part*/ + (u32)j * 16u + 8 /*.dl*/)), pp_ai(0), pp_ai(0), pp_ai(2), pp_ai(0x8008AD6Cu));
                                            }
                                    }
                                ({ u32 _o = m; m += 88u; _o; });
                            }
                        pp_st_u8(0x80156D38u + (u32)index * 20u + 4 /*ResSlot.mode*/, (u8)(pp_ld_s8(0x80140A04u) != 0));
                    }
            }
    }
}

PPRet pp_thunk_res_models_mirror_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_models_mirror_apply((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_models_mirror_apply = { "res_models_mirror_apply", 0x800965BCu, "i", 'v', 32, pp_thunk_res_models_mirror_apply, 'g' };
