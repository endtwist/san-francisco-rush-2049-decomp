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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_snd_group_insert_macros(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_curves(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_keymaps(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_layers(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records);
void pp_snd_group_insert_fx(u16 id, const u8 *data);

s32 pp_sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources);

/* a resource group: {next offset u32, id u16, type u16, offsets[6] u32 (from the end of the 8-byte head)}, big-endian */
static const u8 *group_part(const u8 *group, s32 k)
{
    return group + mxr_be32(group + 8 + k * 4) + 8;
}

s32 pp_sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources)
{
    const u8 *group;
    if (snd_engine.initialized && snd_group_stack.count < 128) {
        group = groups;
        while (mxr_be32(group) != 4294967295u) {
            if (mxr_be16(group + 4) == identifier) {
                NAT_AT(snd_group_slots, snd_group_stack.count).group = (void *)group;
                pp_snd_group_insert_macros(group_part(group, 0), resources);
                pp_snd_group_insert_sdir(group_part(group, 1), address, records);
                pp_snd_group_insert_curves(group_part(group, 2), resources);
                pp_snd_group_insert_keymaps(group_part(group, 3), resources);
                pp_snd_group_insert_layers(group_part(group, 4), resources);
                if (mxr_be16(group + 6) == 1) {
                    pp_snd_group_insert_fx(identifier, group_part(group, 5));
                }
                snd_group_stack.count = (s16)(snd_group_stack.count + 1);
                return 1;
            }
            group = group + mxr_be32(group);
        }
    }
    return 0;
}

PPRet pp_thunk_sndPushGroup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndPushGroup(mxr_ptr(a[0].v.i), (u16)a[1].v.i, a[2].v.i, mxr_ptr(a[3].v.i), mxr_ptr(a[4].v.i));
    return r;
}
const PPPortInfo pp_info_sndPushGroup = { "sndPushGroup", 0x8001536Cu, "iiiii", 'i', 32, pp_thunk_sndPushGroup, 'g' };
