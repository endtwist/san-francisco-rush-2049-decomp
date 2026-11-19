/*
 * profile_ctrl_config_set — copies a new 11-byte control config into a profile.
 *
 * Takes a profile handle and a pointer to an 11-byte control config. When the
 * handle has profile data and the config at profile +60 differs from the new one
 * (memcmp), the new bytes are copied to the handle's object (+33) and to the
 * profile (+60), the checksum word at +56 is recomputed over them and 15 bytes
 * from +56 are marked dirty in the pak note.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, config copy +33, link +44) -> ProfileSlot (data) -> ProfileBlock (ctrl_sum +56,
 * ctrl +60). memcmp / memcpy stay registry calls on the N64 addresses of the typed objects (their effect on the words is replayed from the recording,
 * and the checksum reads the block the callee left); pak_block_checksum and pak_note_mark_dirty are native functions called directly.
 * The config pointer is an N64 address of caller memory, passed on only.
 *
 * dc-inline: 0x800B466C, 0x800A2504, 0x800A1DD4
 *
 * ROM: 0x800CCE5C (160 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef pak_block_checksum   /* the native functions are called directly */
#undef pak_note_mark_dirty

void pp_profile_ctrl_config_set(ProfileRef *arg0, u32 arg1);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);
u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_ctrl_config_set(ProfileRef *arg0, u32 arg1)
{
    ProfileSlot *obj = arg0->slot;
    ProfileBlock *p;

    if (obj->next != NULL) {
        p = obj->next->data;
        if (rom_memcmp(nat_map_n64(&p->ctrl[0]), arg1, 11) != 0) {
            rom_memcpy(nat_map_n64(&obj->ctrl[0]), arg1, 11);
            rom_memcpy(nat_map_n64(&p->ctrl[0]), arg1, 11);
            p->ctrl_sum = (s32)pp_pak_block_checksum(&p->ctrl[0], 11);
            pp_pak_note_mark_dirty(obj->note, nat_map_n64(p) + 56u, 15);   /* ctrl_sum is the first member: &p->ctrl_sum is the object's own address */
        }
    }
}

PPRet pp_thunk_profile_ctrl_config_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_ctrl_config_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_ctrl_config_set = { "profile_ctrl_config_set", 0x800CCE5Cu, "ii", 'v', 32, pp_thunk_profile_ctrl_config_set, 'g' };
