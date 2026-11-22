/*
 * pak_ghost_entry_add — adds the ghost profile of a Controller Pak note to the ghost profile list.
 *
 * Returns 0 when the note's handle is already in the list at 0x8012E6D8 (an entry's note handle, +8 of its slot record) or has no image after pak_note_load.
 * Otherwise it takes the handle cell and the slot record of the note's port and file (64 * port + 4 * file from 0x8013C128, 0x300 * port + 0x30 * file
 * from 0x8013E5D8), points the cell at the record and the record at the note and at the note's data, installs the note's two callbacks (0x80094C28,
 * 0x800949D4), checks the data with pak_note_check_repair (pass 0 and, when that returns nonzero, pass 1; a zero from pass 1 gives 0), copies the name
 * (13 bytes from data +0xD), two words (from +4) and the control config (11 bytes from +0x3C) into the record, loads the 21 general options from
 * the profile when the options are not synced yet and the list is empty (the language to 0x8013FEC8, lang_update, update_viewport), inserts the
 * cell before the first entry whose name sorts above the new one (rom strcmp), merges the player's records and releases the image. Returns the cell.
 *
 * Native: the list is the chain of ProfileRef cells that ghost_refs_a starts (the head word is declared GhostRefA* for its other users; the thunk makes it the
 * cell it names, and a record's link is the next cell), the cell a ProfileRef of
 * ghost_profile_refs[], the record a ProfileSlot of ghost_profile_slots[] (note, w12 / w16, name, ctrl, next = the data handle, whose word is
 * the ProfileBlock the note image is). The live options are the members of `options` in N64 order (option_cell, as profile_options_sync). The
 * checks, the loads, strcmp, list_insert_before, records_merge_player, pak_note_image_release, lang_update and update_viewport are registry calls with the N64
 * addresses of the typed objects until the switch (pak_note_check_repair is converted: a direct call in the end state); the three copies
 * are the C library in the end state. A port or file outside the 64 cells is a fault.
 *
 * ROM: 0x800C7EC8 (628 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_language.h"
#include "native/nat_stage.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);

ProfileRef *pak_ghost_entry_add(PakNoteHandle *entry);
s32 (pak_note_check_repair)(ProfileRef *handle, s32 repair);   /* the native function; the name in parentheses bypasses the registry macro of rom_calls.h */

/* option i of the 21 general options (the byte 0x80146108 + i) */
static s8 *option_cell(s32 i)
{
    s8 *const cells[21] = {
        &options.value, &options.radar_on, &options.clock_on, &options.countdown_clock_on, &options.tach_on, &options.speedo_on,
        &options.odometer_on, &options.counters_on, &options.shifter_on, &options.metric, &options.player_arrows, &options.coin_display,
        &options.music_volume, &options.sfx_volume, &options.song, &options.music_mode, &options.language, (s8 *)&unk_80146119,
        &options.wrong_way_on, &options.screen_x_offset, &options.screen_y_offset,
    };

    return cells[i];
}

/* the check of the note's data: the registry call in the harness, the direct call in the end state */
static s32 check(ProfileRef *cell, s32 repair)
{
    s32 result = 0;

    NAT_CALL(result = pak_note_check_repair(nat_map_n64(cell), (u32)repair), result = (pak_note_check_repair)(cell, repair));
    return result;
}

ProfileRef *pak_ghost_entry_add(PakNoteHandle *entry)
{
    ProfileRef *node;
    PakNote *note;
    ProfileRef *cell;
    ProfileSlot *record;
    ProfileBlock *block;
    s32 index;
    s32 i;

    for (node = (ProfileRef *)ghost_refs_a.first; node != NULL; node = node->slot->link) {
        if (nat_map_n64(node->slot->note) == nat_map_n64(entry))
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
    note->func = 0x80094C28u;                  /* ghost_entries_drop */
    note->func_arg = 0x800949D4u;                 /* ghost_ref_replace */
    record->next = (ProfileData *)nat_obj_at(NAT_SID_ProfileData, (u32)note->enabled);
    if (check(cell, 0) != 0) {
        if (check(cell, 1) == 0)
            return NULL;
    }
    block = record->next->data;
    NAT_CALL(rom_memcpy(nat_map_n64(&record->name[0]), nat_map_n64(&block->head[13]), 0xD), memcpy(record->name, &block->head[13], 13));
    NAT_CALL(rom_memcpy(nat_map_n64(&record->w12), nat_map_n64(&block->head[4]), 8),
             record->w12 = (s32)nat_be32(block->head, 4); record->w16 = (s32)nat_be32(block->head, 8));
    NAT_CALL(rom_memcpy(nat_map_n64(&record->ctrl[0]), nat_map_n64(&block->ctrl[0]), 0xB), memcpy(record->ctrl, block->ctrl, 11));
    if (options_80117428.synced == 0 && ghost_refs_a.first == NULL) {
        s32 language;

        for (i = 0; i != 0x15; i++)
            *option_cell(i) = (s8)profile_option_get(nat_map_n64(cell), (u32)(i & 0xFF));
        unk_80146119 = 1;
        language = profile_option_get(nat_map_n64(cell), 0x10);
        options.language = (s8)language;
        nat_language_set((s16)(u16)language);
        lang_update();
        update_viewport((s32)options.screen_x_offset, (s32)options.screen_y_offset);
    }
    for (node = (ProfileRef *)ghost_refs_a.first; node != NULL; node = node->slot->link) {
        if (rom_strcmp(nat_map_n64(&node->slot->name[0]), nat_map_n64(&record->name[0])) > 0)
            break;
    }
    list_insert_before(0x8012E6D8u, nat_map_n64(cell), nat_map_n64(node));
    records_merge_player(nat_map_n64(cell));
    pak_note_image_release(nat_map_n64(cell));
    return cell;
}

PPRet pp_thunk_pak_ghost_entry_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make it the cell it names (the cells and the records are roots) */
    ghost_refs_a.first = (GhostRefA *)nat_map_host(nat_peek_u32(0x8012E6E0u));
    r.i = nat_map_n64(pak_ghost_entry_add((PakNoteHandle *)nat_ptr(a[0].v.i)));
    return r;
}
const PPPortInfo pp_info_pak_ghost_entry_add = { "pak_ghost_entry_add", 0x800C7EC8u, "i", 'i', 32, pp_thunk_pak_ghost_entry_add, 'h' };
