/*
 * profile_load — loads a player profile from its pak note.
 *
 * Takes a profile handle; returns 1 when the profile is available and 0 when it is not. A handle that already has profile data
 * returns 1 at once. Otherwise the note is read (pak_note_load) and its data attached; if there is none the result is 0. The data
 * is then run through pak_note_check_repair (pass 0 and, when that returns nonzero, pass 1; a zero from pass 1 after a nonzero
 * pass 0 gives 0) and the stored control config is applied with profile_ctrl_config_set. When the profile name equals the cheat
 * name, the CHEATS menu item (cheat_menu_on) is switched on, the all-cars, all-tracks and all-parts cheats are set and everything
 * is unlocked.
 *
 * ROM: 0x800CCEFC (348 bytes)
 */
#include "native/types.h"
#include "native/nat_stage.h"
#include "native/nat_heap.h"
void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls);
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);

s32 pp_profile_load(ProfileRef *h);
s32 pak_note_check_repair(ProfileRef *handle, s32 repair);

s32 pp_profile_load(ProfileRef *h)
{
    ProfileSlot *obj = h->slot;
    PakNote *note;

    if (obj->next != NULL) {
        return 1;
    }
    note = obj->note->note;
    pp_pak_note_load(obj->note, 0, (u32)(s32)note->length);
    if (note->image_handle == NULL) {
        return 0;
    }
    nat_heap_handle_record(note->image_handle, NAT_SID_ProfileBlock);   /* the image read as the profile block */
    obj->next = (ProfileData *)note->image_handle;
    if (pak_note_check_repair(h, 0) && !pak_note_check_repair(h, 1)) {
        return 0;
    }
    pp_profile_ctrl_config_set(h, &obj->ctrl[0]);
    if (strcmp((const char *)&obj->name[0], (const char *)profile_cheat_name) == 0) {
        cheat_menu_on = 1;
        cheat_allcars = 1;
        cheat_alltracks = 1;
        cheat_allparts = 1;
        unlocks.all_unlocked = 1;
    }
    return 1;
}
