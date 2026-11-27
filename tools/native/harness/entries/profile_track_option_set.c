/*
 * profile_track_option_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original takes the setting code (a0), the value (a2) and, in t0, the address of a cell that holds the profile slot (registry arguments 0, 1, 2);
 * the native function takes the profile chain (ProfileOwner) first. The entry builds the chain from the cell by reading the image (dc_profile_view.h:
 * slot, its link at +44, the 0x810 profile bytes the link points at), with the slot's note handle (slot +8) as the native PakNoteHandle object, calls
 * the function and writes the profile bytes back over the block (the option byte and the checksum word it changed; every other word is the value it
 * read).
 */
#include "../tools/native/harness/nat_thunk.h"
#include "dc_profile_view.h"

void profile_track_option_set(const ProfileOwner *owner, u32 code, u32 value);

static PPRet dc_thunk_profile_track_option_set(const PPArg *a)
{
    PPRet r;
    u32 cell = a[2].v.i;
    u32 slot = nt_rd32(cell);
    u32 link = slot ? nat_peek_u32(slot + 44) : 0;
    u32 block = link ? nat_peek_u32(link) : 0;
    u32 note = slot ? nat_peek_u32(slot + 8) : 0;
    DcProfileView *view = dc_profile_view_at(slot);
    u8 bytes[NL_PROFILE_SIZE];

    memset(&r, 0, sizeof r);
    view->object.note = note ? (struct PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, note) : NULL;
    profile_track_option_set(&view->owner, a[0].v.i, a[1].v.i);
    if (block && nl_profile_serialize(&view->fields, bytes, sizeof bytes) == sizeof bytes)
        for (u32 i = 0; i < NL_PROFILE_SIZE; i += 4) {
            u32 w = (u32)bytes[i] << 24 | (u32)bytes[i + 1] << 16 | (u32)bytes[i + 2] << 8 | bytes[i + 3];
            if (w != nat_peek_u32(block + i)) nat_poke_u32(block + i, w);
        }
    free(view);
    return r;
}
const PPPortInfo dc_info_profile_track_option_set = { "profile_track_option_set", 0x800B4738u, "iii", 'v', 32, dc_thunk_profile_track_option_set, 'g' };
