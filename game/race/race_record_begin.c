/*
 * race_record_begin — clears and starts the current player's race record.
 *
 * Clears the 76-byte race record of the current player and fills in the track, the time stamp and the flags.
 *
 * Native: the player is players[current_player] (the current-player byte); its handle_48 is the default_car entry whose ProfileSlot leads (link,
 * data) to the ProfileBlock, and the record is ProfileBlock.rec: the started flag, the elimination flag (options.elimination_rule), the byte of
 * circuit_difficulty[arg0], the track, the stamp (the low 20 bits of the clock word, the bits of the float timer_sec) and a float 0. A player with no
 * loaded profile data, a player byte beyond the four records or a mode beyond 7 is a fault; a mode of 4..7 (a typed circuit code) reads the word the original
 * read behind circuit_difficulty (modes/circuit_tables.h).
 *
 *
 * ROM: 0x800FDF88 (248 bytes)
 */
#include "native/nat_bounds.h"
#include "native/nat_bits.h"
#include "native/nat_profile_blk.h"
#include "modes/circuit_tables.h"

void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
void pp_race_record_begin(s32 arg0);

#define RACE_RECORD_SIZE 76u

void pp_race_record_begin(s32 arg0)
{
    ProfileSlot *slot = NAT_AT(players, current_player).profile->object;
    ProfileBlock *block = pb_data(slot);
    u8 *rec = block->rec;

    memset(rec, 0, RACE_RECORD_SIZE);
    pp_pak_note_mark_dirty(slot->note, rec, RACE_RECORD_SIZE);
    rec[8] = (u8)arg0;
    pb_put32(rec + 12, nat_f32_bits(timer_sec) & 1048575u);
    rec[4] = 1;
    pb_putf(rec + 16, 0.0f);
    if (options.elimination_rule != 0)
        rec[5] = 1;
    rec[7] = (u8)circuit_mode_difficulty((u32)arg0);
}
