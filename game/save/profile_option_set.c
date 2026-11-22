/*
 * profile_option_set — writes one option value into a profile.
 *
 * Arguments are a profile handle, an option selector and a signed value. Nothing
 * happens when the handle has no profile data or the value is already stored.
 * Selectors below 21 are general options, stored at +32 + selector with the
 * checksum word at +28 recomputed over the 21 bytes (25 bytes marked dirty).
 * Selectors 21 and up are per-track options placed by the track index at
 * 0x8014978C like profile_option_get does: indexes 0-5 and 19-24 write the table
 * at +80 (checksum at +72 over 16 bytes), 6-13 the table at +100 (checksum at +92
 * over 12), 14-17 the table at +116 (checksum at +108 over 16) and anything else
 * the table at +136 (checksum at +128 over 8). Each write marks the block dirty in
 * the pak note. An unknown selector writes nothing.
 * Includes a private copy of pak_block_checksum (ROM 0x800B466C): a running
 * value updated per byte, the byte's low three bits choosing subtract, or,
 * and, xor, multiply, divide or add.
 * The table at +80 is written by a helper named profile_track_option_set in the code.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (the note image,
 * native/nat_profile_blk.h). The four tables are one selector-to-byte map each (option_table_index, shared with profile_option_get by
 * copy: each file keeps its own static helper), the checksum is the native pp_pak_block_checksum over the table's bytes (stored in the group's checksum member) and the dirty range
 * is the N64 address of that member, passed with the note handle to pak_note_mark_dirty (a registry call). A handle with
 * a note but no data link is a fault (the original read through address 0).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800B4818 (720 bytes)
 * ROM: 0x800B4738  profile_track_option_set
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty      /* the native function is called directly */
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
#undef pak_block_checksum    /* the native function (game/save/pak_block_checksum.c) is called directly */

u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);

/* the byte (0-based) of the table that `selector` names, -1 for a selector the table has no byte for; table 0: +80, 1: +100, 2: +116, 3: +136 */
static s32 option_table_index(s32 table, u8 selector)
{
    switch (selector) {
    case 21: return table == 0 ? 0 : -1;
    case 22: return table == 0 ? 1 : -1;
    case 23: return table == 0 ? 2 : 0;
    case 24: return table == 0 ? 3 : -1;
    case 26: return table == 0 ? 4 : -1;
    case 27: return table == 0 ? 5 : -1;
    case 28: return table == 0 ? 6 : 1;
    case 29: return table == 0 ? 7 : 2;
    case 30: return table == 0 ? 8 : 3;
    case 31: return table == 0 ? 9 : -1;
    case 32: return table == 2 ? 4 : -1;
    case 33: return table == 2 ? 5 : -1;
    case 34: return table == 2 ? 6 : -1;
    case 35: return table == 2 ? 7 : -1;
    case 36: return table == 2 ? 8 : -1;
    case 37: return table == 1 ? 4 : -1;
    case 38: return table == 1 ? 5 : -1;
    case 39: return table == 1 ? 6 : -1;
    case 40: return table == 1 ? 7 : -1;
    default: return -1;
    }
}

void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data;
    s32 mode;
    s32 table;
    s32 index;
    u8 *field;
    u32 *words;
    /* per table: first byte, bytes the checksum covers, bytes marked dirty from the checksum word (sum_a / sum_6 / sum_4 / sum_5) */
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
    mode = track_index;
    if ((mode >= 0 && mode < 6) || (mode >= 19 && mode < 25)) {
        table = 0;
    } else if (mode >= 6 && mode < 14) {
        table = 1;
    } else if (mode >= 14 && mode < 18) {
        table = 2;
    } else {
        table = 3;
    }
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

PPRet pp_thunk_profile_option_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_option_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_option_set = { "profile_option_set", 0x800B4818u, "iii", 'v', 32, pp_thunk_profile_option_set, 'g' };
