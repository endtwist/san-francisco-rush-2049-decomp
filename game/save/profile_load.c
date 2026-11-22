/*
 * profile_load — loads a player profile from its pak note.
 *
 * Takes a profile handle; returns 1 when the profile is available and 0 when it
 * is not. A handle that already has profile data returns 1 at once. Otherwise the
 * note is read (pak_note_load) and its data attached; if there is none the result
 * is 0. The data is then run through pak_note_check_repair (pass 0 and, when that
 * returns nonzero, pass 1; a zero from pass 1 after a nonzero pass 0 gives 0) and
 * the stored control config is applied with profile_ctrl_config_set.
 * When the profile name (object +20) equals the string at 0x801211CC, the CHEATS
 * menu item (cheat_menu_on) is switched on, cheat values 14, 15 and 16 are set
 * to 1 and byte 0x801148E4 is set to 1.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44, name +20, control config +33); the link is made with
 * nat_obj_at on the handle slot pak_note_load leaves in the note (PakNote.enabled), which is the profile's data handle. pak_note_load,
 * profile_ctrl_config_set and strcmp are not converted or make registry calls of their own: they stay registry
 * calls with the N64 addresses of the typed objects (nat_map_n64) until the switch; pak_note_check_repair is converted (game/save/pak_note_check_repair.c)
 * and is a direct call in the end state.
 *
 * ROM: 0x800CCEFC (348 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef profile_ctrl_config_set    /* the native function is called directly */
void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls);
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);

s32 pp_profile_load(ProfileRef *h);
s32 (pak_note_check_repair)(ProfileRef *handle, s32 repair);   /* the native function; the name in parentheses bypasses the registry macro of rom_calls.h */

/* the check of the note's data: the registry call in the harness, the direct call in the end state */
static s32 check(ProfileRef *h, s32 repair)
{
    s32 result = 0;

    result = (pak_note_check_repair)(h, repair);
    return result;
}

s32 pp_profile_load(ProfileRef *h)
{
    ProfileSlot *obj = h->slot;
    PakNote *note;
    u32 data;

    if (obj->next != NULL) {
        return 1;
    }
    note = obj->note->note;
    pp_pak_note_load(obj->note, 0, (u32)(s32)note->length);
    data = (u32)note->enabled;
    if (data == 0) {
        return 0;
    }
    obj->next = (ProfileData *)nat_obj_at(NAT_SID_ProfileData, data);
    if (check(h, 0) && !check(h, 1)) {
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

PPRet pp_thunk_profile_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_profile_load((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_profile_load = { "profile_load", 0x800CCEFCu, "i", 'i', 32, pp_thunk_profile_load, 'g' };
