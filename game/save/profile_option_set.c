/*
 * profile_option_set — writes one option value into a profile.
 *
 * Arguments are a profile handle, an option selector and a signed value. Nothing happens when the handle has no profile data or the
 * value is already stored. Selectors below 21 are general options, stored with the options checksum recomputed over the 21 bytes
 * (25 bytes marked dirty). Selectors 21 and up are per-track options placed by the track index like profile_option_get does; each
 * table has its own checksum word (covering 16, 12, 16 or 8 bytes). Each write marks the checksum and the bytes behind it dirty in
 * the pak note. An unknown selector writes nothing. A handle with a note but no data link is a fault.
 *
 * dc-inline: 0x800B466C
 * ROM: 0x800B4818 (720 bytes)
 * ROM: 0x800B4738  profile_track_option_set
 */
#include "native/nat_profile_blk.h"
#include "save/profile_options.h"
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);

u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);

void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data;
    s32 table;
    s32 index;
    u8 *field;
    u32 *words;
    /* per table: first byte, bytes the checksum covers, bytes marked dirty from the checksum word */
    static const u32 first[4] = { 80, 100, 116, 136 };
    static const u32 sum_len[4] = { 16, 12, 16, 8 };
    static const u32 dirty_len[4] = { 20, 16, 20, 12 };

    if (slot->next == NULL) {
        return;
    }
    data = pb_data(slot);
    if (selector < 21) {
        field = pb_at(data, 32u + selector, 1);
        if (value == (s8)*field) {
            return;
        }
        *field = (u8)value;
        data->opt_sum = pp_pak_block_checksum(pb_at(data, 32, 21), 21);
        pp_pak_note_mark_dirty(slot->note, &data->opt_sum, 25);
        return;
    }
    table = option_table_of_track(track_index);
    index = option_table_index(table, selector);
    if (index < 0) {
        return;
    }
    field = pb_at(data, first[table] + (u32)index, 1);
    if (value == (s8)*field) {
        return;
    }
    *field = (u8)value;
    words = table == 0 ? &data->sum_a : table == 1 ? &data->sum_6 : table == 2 ? &data->sum_4 : &data->sum_5;
    *words = pp_pak_block_checksum(pb_at(data, first[table], sum_len[table]), sum_len[table]);
    pp_pak_note_mark_dirty(slot->note, words, dirty_len[table]);
}
