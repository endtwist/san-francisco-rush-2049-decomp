/*
 * circuit_code_apply — decodes an entered race code, checks it and starts a race record from it.
 *
 * First it decodes the string `code` with code_string_decode (which turns the text
 * into bits and verifies its checksum; a failure returns 0), then reads its fields: 3
 * bits (an index into the limit table at 0x80111784), 1 bit, 5 bits (a multiplier that
 * must be nonzero and below four times that table entry), 20 bits, 3 bits and six
 * 9-bit values. The six values are ranked; the largest must not exceed
 * table[0] * multiplier and their sum must equal the sum of the six words of the
 * table at 0x8011176C times the multiplier, or it returns 0. On success it calls
 * race_record_begin, stores the fields in the local player's session record (profile
 * data +1780 of the player's object), copies the six values as s16 into a 12-byte row
 * of 0x80155148, calls circuit_session_rebuild and returns 1.
 *
 * Native: the fields are a local array of words that pp_code_bits_read fills, the ranking is a local array of indices. The limit table is circuit_mode[].track_count (an index of four or
 * more is a fault: the original read the words behind the table), the weight table place_points[], the player's session record the bytes at +1780
 * of the profile block (nat_profile_blk.h), the per-port values code_race_count[] and circuit_score_rows[port].score[] (the 12-byte rows of 0x80155148,
 * heap_types.spec). The code string is a byte run the caller owns (the thunk opens a window on it for the call to code_string_decode). A field
 * that code_bits_read could not read keeps 0 (the original used whatever its frame held). race_record_begin, circuit_session_rebuild (through the profile
 * owner view) and the bit-stream routines are called directly. No session calls it: verified on seeds that the reference port records.
 *
 * dc-const: 80111770=0000001E,80111774=00000014,80111778=0000000F,8011177C=0000000A,80111780=00000005   (weights 1..5: a code the bound check rejects never reads them, and without them the replay's sum check would reject the code a mutant let through)
 *
 * ROM: 0x800FE080 (1068 bytes)
 *
 * dc-direct: 0x800DC628=game/save/code_bits_begin.c, 0x800DC57C=game/save/code_bits_read.c, 0x800FDF88=game/race/race_record_begin.c, 0x800F34D8=game/modes/circuit_session_rebuild.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
#include "modes/modes.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "native/nat_profile_view.h"
s32 pp_code_string_decode(const u8 *str);
s32 pp_code_bits_begin(u32 a, u32 b);                         /* save/code_bits_begin.c */
s32 pp_code_bits_read(u32 *dest, u32 count);                  /* save/code_bits_read.c */
void pp_race_record_begin(s32 arg0);                          /* race/race_record_begin.c */
void pp_circuit_session_rebuild(const ProfileOwner *owner);   /* modes/circuit_session_rebuild.c */

s32 pp_circuit_code_apply(const u8 *code);

/* the fields of the code in the order they are read: limit index (3 bits), flag (1), multiplier (5), word (20), byte (3), six 9-bit values */
enum { F_INDEX, F_FLAG, F_MULT, F_WORD, F_BYTE, F_VALUES, F_COUNT = F_VALUES + 6 };

s32 pp_circuit_code_apply(const u8 *code)
{
    u32 f[F_COUNT] = { 0 };        /* the fields: a field that could not be read keeps 0 */
    s32 order[6];
    s32 i;
    s32 j;
    s32 t;
    u32 wsum;
    u32 vsum;
    ProfileBlock *data;
    PlayerRec *player;
    ProfileView view;

    pp_code_bits_begin(86, 14);
    if (pp_code_string_decode(code) == 0) {
        return 0;
    }
    pp_code_bits_read(&f[F_INDEX], 3);
    pp_code_bits_read(&f[F_FLAG], 1);
    pp_code_bits_read(&f[F_MULT], 5);
    pp_code_bits_read(&f[F_WORD], 20);
    pp_code_bits_read(&f[F_BYTE], 3);
    for (i = 0; i < 6; i++) {
        pp_code_bits_read(&f[F_VALUES + (u32)i], 9);
    }
    if (f[F_MULT] == 0 || f[F_MULT] >= (u32)NAT_AT(circuit_mode, f[F_INDEX]).track_count * 4) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        order[i] = i;
    }
    for (i = 0; i < 5; i++) {
        for (j = i + 1; j < 6; j++) {
            if (f[F_VALUES + (u32)order[i]] < f[F_VALUES + (u32)order[j]]) {
                t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    }
    if ((u32)place_points[0] * f[F_MULT] < f[F_VALUES + (u32)order[0]]) {
        return 0;
    }
    wsum = 0;
    for (i = 0; i < 6; i++) {
        wsum = wsum + (u32)place_points[i];
    }
    vsum = 0;
    for (i = 0; i < 6; i++) {
        vsum = vsum + f[F_VALUES + (u32)order[i]];
    }
    if (vsum != wsum * f[F_MULT]) {
        return 0;
    }
    data = pb_data(NAT_AT(players, current_player).profile->object);
    pp_race_record_begin((s32)f[F_INDEX]);
    *pb_at(data, 1786, 1) = 1;
    *pb_at(data, 1785, 1) = (u8)f[F_FLAG];
    *pb_at(data, 1789, 1) = (u8)f[F_MULT];
    player = &NAT_AT(players, current_player);
    NAT_AT(code_race_count, player->port) = (u8)f[F_MULT];
    pb_put32(pb_at(data, 1792, 4), f[F_WORD]);
    *pb_at(data, 1787, 1) = (u8)f[F_BYTE];
    for (i = 0; i < 6; i++) {
        NAT_AT(circuit_score_rows, player->port).score[i] = (u16)(s16)f[F_VALUES + (u32)i];
    }
    pp_circuit_session_rebuild(current_player < 4 ? nat_profile_view_of(&view, players[current_player].profile) : NULL);
    return 1;
}

PPRet pp_thunk_circuit_code_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    const u8 *code = nat_win_open(&w, a[0].v.i, NAT_WIN);

    nat_win_map(&w);
    r.i = (u32)pp_circuit_code_apply(code);
    nat_win_unmap(&w);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_circuit_code_apply = { "circuit_code_apply", 0x800FE080u, "i", 'i', 32, pp_thunk_circuit_code_apply, 'g' };
