/*
 * pak_ghost_entry_add — adds the ghost profile of a Controller Pak note to the ghost profile list.
 *
 * Returns 0 when the note is already in the list (ghost_refs_a) or has no image after pak_note_load. Otherwise it takes the profile
 * cell and slot record of the note's port and file, links the cell to the record and the record to the note and its image, installs
 * the note's two callbacks (ghost_entries_drop, ghost_ref_replace) and checks the image with pak_note_check_repair (pass 0 and, when
 * that returns nonzero, pass 1; a zero from pass 1 gives 0). It copies the name, the two identity words and the control
 * configuration from the image into the record; when the options are not synced yet and the list is empty it loads the 21 general
 * options from the profile (language, lang_update, update_viewport). It inserts the cell before the first entry whose name sorts
 * above the new one, merges the player's records and releases the image. Returns the cell. A port or file outside the 64 cells is a
 * fault.
 *
 * ROM: 0x800C7EC8 (628 bytes)
 */
#include "save/pak_note_cb.h"
#include "native/nat_bounds.h"
#include "native/nat_language.h"
#include "native/nat_str.h"
#include "native/nat_list.h"
s32 pp_profile_option_get(ProfileRef *owner, u8 selector);
void pp_lang_update(void);
void pp_update_viewport(s32 x, s32 y);
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);
void pp_records_merge_player(const ProfileRef *handle);   /* save/records_merge_player.c */
void pp_pak_note_image_release(PakImageObj *obj);   /* objects/pak_note_image_release.c: the callers hand it the profile slot */

ProfileRef *pp_pak_ghost_entry_add(PakNoteHandle *entry);
NAT_LIST_CHECK(GhostRefHeadA, first, last);
s32 pak_note_check_repair(ProfileRef *handle, s32 repair);

/* the i-th of the 21 general options */
static s8 *option_cell(s32 i)
{
    s8 *const cells[21] = {
        &options.value, &options.radar_on, &options.clock_on, &options.countdown_clock_on, &options.tach_on, &options.speedo_on,
        &options.odometer_on, &options.counters_on, &options.shifter_on, &options.metric, &options.player_arrows, &options.coin_display,
        &options.music_volume, &options.sfx_volume, &options.song, &options.music_mode, &options.language, (s8 *)&language_chosen,
        &options.wrong_way_on, &options.screen_x_offset, &options.screen_y_offset,
    };

    return cells[i];
}

ProfileRef *pp_pak_ghost_entry_add(PakNoteHandle *entry)
{
    ProfileRef *node;
    PakNote *note;
    ProfileRef *cell;
    ProfileSlot *record;
    ProfileBlock *block;
    s32 index;
    s32 i;

    for (node = (ProfileRef *)ghost_refs_a.first; node != NULL; node = node->slot->link) {
        if (node->slot->note == entry)
            return NULL;
    }
    pp_pak_note_load(entry, 0, (u32)entry->note->length);
    note = entry->note;
    if (note->enabled == 0)
        return NULL;
    index = (s32)note->port * 16 + (s32)note->file;
    cell = &NAT_AT(ghost_profile_refs, index);
    record = &NAT_AT(ghost_profile_slots, index);
    cell->slot = record;
    record->note = entry;
    note->func = PAK_NOTE_FUNC_GHOST_ENTRIES_DROP;
    note->func_arg = PAK_NOTE_FUNC_ARG_GHOST_REF_REPLACE;
    record->next = (ProfileData *)nat_obj_at(NAT_SID_ProfileData, (u32)note->enabled);
    if (pak_note_check_repair(cell, 0) != 0) {
        if (pak_note_check_repair(cell, 1) == 0)
            return NULL;
    }
    block = record->next->data;
    memcpy(record->name, &block->head[13], 13);
    record->w12 = (s32)nat_be32(block->head, 4); record->w16 = (s32)nat_be32(block->head, 8);
    memcpy(record->ctrl, block->ctrl, 11);
    if (options_sync.synced == 0 && ghost_refs_a.first == NULL) {
        s32 language;

        for (i = 0; i != 0x15; i++)
            *option_cell(i) = (s8)pp_profile_option_get(cell, (u8)(i & 0xFF));
        language_chosen = 1;
        language = pp_profile_option_get(cell, 0x10);
        options.language = (s8)language;
        nat_language_set((s16)(u16)language);
        pp_lang_update();
        pp_update_viewport((s32)options.screen_x_offset, (s32)options.screen_y_offset);
    }
    for (node = (ProfileRef *)ghost_refs_a.first; node != NULL; node = node->slot->link) {
        if (strcmp((const char *)&node->slot->name[0], (const char *)&record->name[0]) > 0)
            break;
    }
    pp_list_insert_before((NatList *)&ghost_refs_a, cell, node);
    pp_records_merge_player(cell);
    pp_pak_note_image_release((PakImageObj *)cell->slot);
    return cell;
}

PPRet pp_thunk_pak_ghost_entry_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make it the cell it names (the cells and the records are roots) */
    ghost_refs_a.first = (GhostRefA *)nat_map_host(nat_peek_u32(0x8012E6E0u));
    r.i = nat_map_n64(pp_pak_ghost_entry_add((PakNoteHandle *)nat_ptr(a[0].v.i)));
    return r;
}
const PPPortInfo pp_info_pak_ghost_entry_add = { "pak_ghost_entry_add", 0x800C7EC8u, "i", 'i', 32, pp_thunk_pak_ghost_entry_add, 'h' };
