/*
 * race_record_begin — clears and starts the current player's race record.
 *
 * Clears the 76-byte race record of the current player and fills in the track,
 * the time stamp and the flags.
 *
 * Native: the player is players[unk_801543D4] (the current-player byte); its handle_48 is the default_car entry whose ProfileSlot leads
 * (link, data) to the ProfileBlock, and the record is ProfileBlock.rec (note image +0x6F4): +4 started flag, +5 elimination flag
 * (options.elimination_rule), +7 the byte of arr_801117B4[arg0], +8 the track, +12 the stamp (the low 20 bits of the clock word, the
 * bits of the float timer_sec), +16 the float 0. The clear is a memset of the typed record (a registry call under the harness); the
 * slot's note gets the dirty range of the clear through pak_note_mark_dirty (native, called directly). A player with no loaded profile
 * data, a player byte beyond the four records or a track index beyond arr_801117B4 is a fault.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4
 *
 * ROM: 0x800FDF88 (248 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_bits.h"
#include "native/nat_stage.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty   /* the native function is called directly */

void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);
void pp_race_record_begin(s32 arg0);

#define RACE_RECORD_SIZE 76u

void pp_race_record_begin(s32 arg0)
{
    ProfileSlot *slot = NAT_AT(players, unk_801543D4).handle_48->object;
    ProfileBlock *block = pb_data(slot);
    u8 *rec = block->rec;

    NAT_CALL(rom_memset(nat_map_n64(rec), 0, RACE_RECORD_SIZE), memset(rec, 0, RACE_RECORD_SIZE));
    pp_pak_note_mark_dirty(slot->note, nat_map_n64(rec), RACE_RECORD_SIZE);
    rec[8] = (u8)arg0;
    pb_put32(rec + 12, nat_f32_bits(timer_sec) & 1048575u);
    rec[4] = 1;
    pb_putf(rec + 16, 0.0f);
    if (options.elimination_rule != 0)
        rec[5] = 1;
    rec[7] = (u8)NAT_AT(arr_801117B4, arg0);
}

PPRet pp_thunk_race_record_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_record_begin((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_record_begin = { "race_record_begin", 0x800FDF88u, "i", 'v', 32, pp_thunk_race_record_begin, 'g' };
