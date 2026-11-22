/*
 * pak_note_check_repair — checks the blocks of a profile note and, in repair mode, rewrites the bad ones.
 *
 * Takes a profile handle and a repair flag; returns 1 when a block of the note image is found bad, else 0. The image is the ProfileBlock the slot's data
 * handle points at, the pak handle the slot's note handle.
 *  - Version byte (+0xC) not 0x10: with repair the note is deleted (pak_note_delete) and the result is 0; without it the result is 1.
 *  - Each block's stored checksum word is compared with pak_block_checksum over the bytes after it. A bad block, with repair:
 *      header (+0 over +4, 0x18): the checksum is stored again and marked dirty (4 bytes);
 *      general options (+0x1C over +0x20, 0x15): the 21 live option bytes are written back with profile_option_set;
 *      control config (+0x38 over +0x3C, 0xB): the defaults (profile_controls_default of the slot's copy, whose last byte is set to 1) are copied in, the
 *        checksum is stored again, 0xF bytes marked dirty;
 *      the four mode groups (+0x48 / +0x5C / +0x6C / +0x80 over 0x10 / 0xC / 0x10 / 8): the per-track options 0x15 .. 0x28 are written back from the live
 *        bytes with the track index set to 0 / 6 / 0xE / 0x12 around it, the group (checksum word and bytes) is zeroed and marked dirty;
 *    then the record tables (+0x8C 6 x 0x60, +0x50C 4 x 0x40, +0x60C 8 x 0xC, +0x66C 1 x 0x18, +0x684 4 x 0x1C, +0x6F4 1 x 0x4C): each entry's first word
 *    against the sum of the rest, a bad entry zeroed and marked dirty; and the 13 car records (+0x740, 16 bytes, the sum over 12): a bad one is rebuilt
 *    with profile_car_parts_default_set and marked dirty.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, copy of the control config +33, link +44) -> ProfileData -> ProfileBlock; the stored
 * checksum words are members (opt_sum, ctrl_sum, sum_a / sum_6 / sum_4 / sum_5) or the first word of a byte table entry (read and written big-endian
 * with be32 / put_be32), the live options the members of `options` in N64 order (option_cell, option_cell2). pak_block_checksum is the native pp_pak_block_checksum over
 * the block's bytes, called directly. pak_note_mark_dirty, pak_note_delete, profile_option_set, profile_controls_default and
 * profile_car_parts_default_set are registry calls with the N64 address of the typed objects (a dirty range is the address of the block bytes) until the
 * switch; the clears and the copy are the C library in the end state. A handle without a slot or data link is a fault (the original read low memory).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800C7818 (1704 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#undef pak_note_delete           /* the native function is called directly */
void pak_note_delete(PakNoteHandle *node);
#undef pak_note_check_repair   /* rom_calls.h: the registry call macro of this function */
#undef pak_block_checksum      /* the native functions are called directly */
#undef pak_note_mark_dirty
#undef profile_option_set
#undef profile_controls_default
#undef profile_car_parts_default_set
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);
void pp_profile_controls_default(s8 *controls);
void pp_profile_car_parts_default_set(ProfileRef *p, s32 idx);

s32 pak_note_check_repair(ProfileRef *handle, s32 repair);
u32 pp_pak_block_checksum(const u8 *data, u32 size);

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

/* option byte 0x15 + j of the options array, the 20 per-track options (the byte 0x8014611D + j) */
static s8 *option_cell2(s32 j)
{
    s8 *const cells[20] = {
        &options.track_value, &options.extra_cars, &options.ai_difficulty, &options.diff, &options.unk_19, &options.unk_1A, &options.track_variant,
        &options.mirror_mode, &options.unk_1D, &options.unk_1E, &options.elimination_rule, &options.stunt_win_type, &options.unk_21,
        &options.stunt_score_limit, &options.stunt_time_limit_minutes, &options.unk_24, &options.battle_win_type, &options.battle_kill_limit,
        &options.battle_time_limit_minutes, &options.unk_28,
    };

    return cells[j];
}

static u32 be32(const u8 *p) { return nat_be32(p, 0); }

static void put_be32(u8 *p, u32 v)
{
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}

/* the note's handle of the slot, marked dirty for `n` bytes from `range` in the block */
static void write_range(const ProfileSlot *slot, const void *range, u32 n)
{
    pp_pak_note_mark_dirty(slot->note, range, n);
}

/* a table of `lim / stride` entries from `base`: the first word of an entry is the sum of the rest */
static s32 table_check(const ProfileSlot *slot, s32 repair, u8 *base, u32 stride, u32 lim)
{
    s32 bad = 0;
    u32 i;

    for (i = 0; i < lim; i += stride) {
        u8 *e = base + i;

        if (pp_pak_block_checksum(e + 4, stride - 4) != be32(e)) {
            bad = 1;
            if (repair != 0) {
                memset(e, 0, stride);
                write_range(slot, base + i, stride);
            }
        }
    }
    return bad;
}

/* a mode group: the group's options 0x15 .. 0x28 are written back (the track index set to `track` around it), the group cleared and marked dirty */
static void group_reset(ProfileRef *handle, const ProfileSlot *slot, u32 *sum, u8 *bytes, u32 nbytes, s32 track)
{
    s8 saved = track_index;
    s32 i;

    track_index = (s8)(u8)track;
    for (i = 0x15; i != 0x29; i++)
        pp_profile_option_set(handle, (u8)(i & 0xFF), (s8)*option_cell2(i - 0x15));
    track_index = saved;
    *sum = 0; memset(bytes, 0, nbytes);
    write_range(slot, sum, 4 + nbytes);
}

s32 pak_note_check_repair(ProfileRef *handle, s32 repair)
{
    s32 result = 0;
    ProfileSlot *slot = handle->slot;
    ProfileBlock *block;
    s32 i;
    s32 b;

    if (slot == NULL || slot->next == NULL || slot->next->data == NULL)
        pp_fault("pak_note_check_repair: profile without data", 0);
    block = slot->next->data;
    if (block->head[12] != 0x10) {
        if (repair != 0) {
            pak_note_delete(slot->note);
            return 0;
        }
        result = 1;
    }
    if (pp_pak_block_checksum(&block->head[4], 0x18) != be32(block->head)) {
        result = 1;
        if (repair != 0) {
            put_be32(block->head, pp_pak_block_checksum(&block->head[4], 0x18));
            write_range(slot, block->head, 4);
        }
    }
    if (pp_pak_block_checksum(block->opts, 0x15) != block->opt_sum) {
        result = 1;
        if (repair != 0) {
            for (i = 0; i != 0x15; i++)
                pp_profile_option_set(handle, (u8)(i & 0xFF), (s8)*option_cell(i));
        }
    }
    if (pp_pak_block_checksum(block->ctrl, 0xB) != (u32)block->ctrl_sum) {
        result = 1;
        if (repair != 0) {
            pp_profile_controls_default((s8 *)&slot->ctrl[0]);
            slot->ctrl[10] = 1;
            memcpy(block->ctrl, slot->ctrl, 11);
            block->ctrl_sum = (s32)pp_pak_block_checksum(block->ctrl, 0xB);
            write_range(slot, &block->ctrl_sum, 0xF);
        }
    }
    for (b = 0; b < 4; b++) {
        static const u32 LEN[4] = { 0x10, 0xC, 0x10, 8 };
        static const s32 TRACK[4] = { 0, 6, 0xE, 0x12 };
        u32 *sum = b == 0 ? &block->sum_a : b == 1 ? &block->sum_6 : b == 2 ? &block->sum_4 : &block->sum_5;
        u8 *bytes = b == 0 ? block->a : b == 1 ? block->b6 : b == 2 ? block->b4 : block->b5;

        if (pp_pak_block_checksum(bytes, LEN[b]) != *sum) {
            result = 1;
            if (repair != 0)
                group_reset(handle, slot, sum, bytes, LEN[b], TRACK[b]);
        }
    }
    result |= table_check(slot, repair, block->prog_a, 0x60, 0x240);
    result |= table_check(slot, repair, block->prog_b, 0x40, 0x100);
    result |= table_check(slot, repair, block->prog_c, 0xC, 0x60);
    result |= table_check(slot, repair, block->prog_d, 0x18, 0x18);
    result |= table_check(slot, repair, block->prog_e, 0x1C, 0x70);
    result |= table_check(slot, repair, block->rec, 0x4C, 0x4C);
    for (i = 0; i != 0xD; i++) {
        u8 *e = &block->cars[i << 4];

        if (pp_pak_block_checksum(e + 4, 0xC) != be32(e)) {
            result = 1;
            if (repair != 0) {
                pp_profile_car_parts_default_set(handle, i);
                write_range(slot, &block->cars[i << 4], 0x10);
            }
        }
    }
    return result;
}

PPRet pp_thunk_pak_note_check_repair(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ProfileRef *handle = (ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i);   /* a heap object: its pointer members make the slot, the data handle and the block */

    r.i = (u32)pak_note_check_repair(handle, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_check_repair = { "pak_note_check_repair", 0x800C7818u, "ii", 'i', 32, pp_thunk_pak_note_check_repair, 'h' };
