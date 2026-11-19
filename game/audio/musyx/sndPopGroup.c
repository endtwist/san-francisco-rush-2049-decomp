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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

s32 pp_sndPopGroup(void);

/* a resource group: {next offset u32, id u16, type u16, offsets[6] u32 (from the end of the 8-byte head)}, big-endian */
static const u8 *group_part(const u8 *group, s32 k)
{
    return group + mxr_be32(group + 8 + k * 4) + 8;
}

s32 pp_sndPopGroup(void)
{
    const u8 *group;
    if (snd_engine.initialized != 0 && snd_group_stack.count != 0) {
        group = (const u8 *)NAT_AT(snd_group_slots, --snd_group_stack.count).group;
        snd_group_remove_macros(nat_map_n64(group_part(group, 0)));
        snd_group_remove_sdir(nat_map_n64(group_part(group, 1)));
        snd_group_remove_curves(nat_map_n64(group_part(group, 2)));
        snd_group_remove_keymaps(nat_map_n64(group_part(group, 3)));
        snd_group_remove_layers(nat_map_n64(group_part(group, 4)));
        if (mxr_be16(group + 6) == 1) {
            snd_group_remove_fx(mxr_be16(group + 4));
        }
        return 1;
    }
    return 0;
}

PPRet pp_thunk_sndPopGroup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    if (snd_group_stack.count > 0 && snd_group_stack.count <= MX_COUNT(snd_group_slots)) {
        mxr_fix(&snd_group_slots[snd_group_stack.count - 1].group);
    }
    r.i = (u32)pp_sndPopGroup();
    return r;
}
const PPPortInfo pp_info_sndPopGroup = { "sndPopGroup", 0x800154A4u, "", 'i', 32, pp_thunk_sndPopGroup, 'g' };
