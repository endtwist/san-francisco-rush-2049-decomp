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
 * ctrl +60). The config is the caller's 11 bytes; memcmp / memcpy are the C library on the typed objects, pak_block_checksum and pak_note_mark_dirty
 * are native functions called directly.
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

void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls)
{
    ProfileSlot *obj = arg0->slot;
    ProfileBlock *p;

    if (obj->next != NULL) {
        p = obj->next->data;
        if (memcmp(&p->ctrl[0], controls, 11) != 0) {
            memcpy(&obj->ctrl[0], controls, 11);
            memcpy(&p->ctrl[0], controls, 11);
            p->ctrl_sum = (s32)pp_pak_block_checksum(&p->ctrl[0], 11);
            pp_pak_note_mark_dirty(obj->note, &p->ctrl_sum, 15);   /* the checksum word and the config behind it: 15 bytes from the first member (image offset 56) */
        }
    }
}

PPRet pp_thunk_profile_ctrl_config_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_ctrl_config_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (const u8 *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_profile_ctrl_config_set = { "profile_ctrl_config_set", 0x800CCE5Cu, "ii", 'v', 32, pp_thunk_profile_ctrl_config_set, 'g' };
