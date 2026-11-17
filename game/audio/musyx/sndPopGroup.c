/*
 * sndPopGroup — MusyX API: unloads the most recently pushed sound group.
 *
 * If the engine is running and the group stack (count 0x80038390) is not
 * empty, pops the group and removes its macros, sample directory, curves,
 * keymaps and layers, plus its FX table if it is an SFX group (type 1).
 * Returns 1 if a group was popped, otherwise 0.
 *
 * ROM: 0x800154A4 (208 bytes)
 */
#include "pp_rt.h"

s32 pp_sndPopGroup(void);

s32 pp_sndPopGroup(void)
{
    {
        u32 group;
        if (pp_ld_u8(0x8002C630u) != 0 && pp_ld_s16(0x80038390u) != 0)
            {
                group = pp_ld_u32(0x80038398u + (u32)({ u32 _t1 = 0x80038390u; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o - 1); pp_st_s16(_t1, _n); _n; }) * 4u);
                pp_call_v(0x800150C8u, "i", "snd_group_remove_macros", 1, pp_ai(group + pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 0 * 4u) * 1u + 8 * 1u));
                pp_call_v(0x800152A8u, "i", "snd_group_remove_sdir", 1, pp_ai(group + pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 1 * 4u) * 1u + 8 * 1u));
                pp_call_v(0x80015120u, "i", "snd_group_remove_curves", 1, pp_ai(group + pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 2 * 4u) * 1u + 8 * 1u));
                pp_call_v(0x80015178u, "i", "snd_group_remove_keymaps", 1, pp_ai(group + pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 3 * 4u) * 1u + 8 * 1u));
                pp_call_v(0x800151D0u, "i", "snd_group_remove_layers", 1, pp_ai(group + pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 4 * 4u) * 1u + 8 * 1u));
                if (pp_ld_u16(group + 6 /*ResourceGroup.type*/) == 1)
                    {
                        pp_call_v(0x80015348u, "i", "snd_group_remove_fx", 1, pp_ai(pp_ld_u16(group + 4 /*ResourceGroup.id*/)));
                    }
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_sndPopGroup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndPopGroup();
    return r;
}
const PPPortInfo pp_info_sndPopGroup = { "sndPopGroup", 0x800154A4u, "", 'i', 32, pp_thunk_sndPopGroup, 'g' };
