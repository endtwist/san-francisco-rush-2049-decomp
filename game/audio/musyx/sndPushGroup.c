/*
 * sndPushGroup — MusyX API: loads a sound group.
 *
 * Walks the chain of groups in the project data `groups` (each holds the
 * offset of the next, the chain ends at 0xFFFFFFFF) for `identifier`. The
 * found group is pushed on the group stack (pointers from 0x80038398, at
 * most 128) and its macros, sample directory (with sample base `address` and
 * sample records `records`), curves, keymaps, layers and, for SFX groups
 * (type 1), FX table are registered from the resource pool `resources`.
 * Returns 1, or 0 if the engine is not running, the stack is full or the
 * group is not found.
 *
 * ROM: 0x8001536C (312 bytes)
 */
#include "pp_rt.h"

s32 pp_sndPushGroup(u32 groups, u16 identifier, u32 address, u32 records, u32 resources);

s32 pp_sndPushGroup(u32 groups, u16 identifier, u32 address, u32 records, u32 resources)
{
    {
        u32 group;
        if (pp_ld_u8(0x8002C630u) && pp_ld_s16(0x80038390u) < 128)
            {
                group = groups;
                while (pp_ld_u32(group + 0 /*ResourceGroup.next_offset*/) != 4294967295u)
                    {
                        if (pp_ld_u16(group + 4 /*ResourceGroup.identifier*/) == identifier)
                            {
                                pp_st_u32(0x80038398u + (u32)pp_ld_s16(0x80038390u) * 4u, group);
                                pp_call_v(0x80014F14u, "ii", "snd_group_insert_macros", 2, pp_ai(pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 0 * 4u) * 1u + group + 8 * 1u), pp_ai(resources));
                                pp_call_v(0x80015228u, "iii", "snd_group_insert_sdir", 3, pp_ai(pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 1 * 4u) * 1u + group + 8 * 1u), pp_ai(address), pp_ai(records));
                                pp_call_v(0x80014F80u, "ii", "snd_group_insert_curves", 2, pp_ai(pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 2 * 4u) * 1u + group + 8 * 1u), pp_ai(resources));
                                pp_call_v(0x80014FECu, "ii", "snd_group_insert_keymaps", 2, pp_ai(pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 3 * 4u) * 1u + group + 8 * 1u), pp_ai(resources));
                                pp_call_v(0x80015058u, "ii", "snd_group_insert_layers", 2, pp_ai(pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 4 * 4u) * 1u + group + 8 * 1u), pp_ai(resources));
                                if (pp_ld_u16(group + 6 /*ResourceGroup.type*/) == 1)
                                    {
                                        pp_call_v(0x80015318u, "ii", "snd_group_insert_fx", 2, pp_ai(identifier), pp_ai(pp_ld_u32(group + 8 /*ResourceGroup.offsets*/ + 5 * 4u) * 1u + group + 8 * 1u));
                                    }
                                pp_st_s16(0x80038390u, (s16)(pp_ld_s16(0x80038390u) + 1));
                                return 1;
                            }
                        group = group + pp_ld_u32(group + 0 /*ResourceGroup.next_offset*/) * 1u;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_sndPushGroup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndPushGroup(a[0].v.i, (u16)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_sndPushGroup = { "sndPushGroup", 0x8001536Cu, "iiiii", 'i', 32, pp_thunk_sndPushGroup, 'g' };
