/*
 * profile_load_or_init — loads a profile from its pak note or makes a new one.
 *
 * Takes a profile handle. When the handle's object has a pak note (+8) the
 * profile is loaded from it, and on success the note is released with
 * pak_note_delete. When there is no note a fresh profile is built with
 * profile_init.
 * The ROM carries private copies of profile_load (ROM 0x800CCEFC), profile_init
 * (ROM 0x800CCCCC) and profile_car_parts_default_set (ROM 0x800C760C); the native
 * code calls the converted functions of those files, whose registry calls are
 * the ones the private copies made.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8). pak_note_delete is a registry call with the N64 address of the note
 * handle (it makes registry calls of its own); the checksum inside profile_init is the native pak_block_checksum (dc-inline).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800CD058 (156 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef pak_note_delete           /* the native function is called directly */
void pak_note_delete(PakNoteHandle *node);

void pp_profile_init(ProfileRef *h);
s32 pp_profile_load(ProfileRef *h);
void pp_profile_load_or_init(ProfileRef *h);

void pp_profile_load_or_init(ProfileRef *h)
{
    ProfileSlot *slot = h->slot;

    if (slot->note != NULL) {
        if (pp_profile_load(h)) {
            pak_note_delete(slot->note);
        }
    } else {
        pp_profile_init(h);
    }
}

PPRet pp_thunk_profile_load_or_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_load_or_init((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_profile_load_or_init = { "profile_load_or_init", 0x800CD058u, "i", 'v', 32, pp_thunk_profile_load_or_init, 'g' };
