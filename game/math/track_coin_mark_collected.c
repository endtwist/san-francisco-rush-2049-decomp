/*
 * track_coin_mark_collected — sets a bit in the player's saved track record and saves the profile.
 *
 * Despite its name it does no interpolation. It does nothing while game state bit 3 (value 8) is
 * set. Otherwise, with `player` the slot in the player table at 0x8014A118 and `bit`
 * the bit number, it ORs (1 << bit) into two 16-bit fields (offsets 232 and 808) of
 * the track's 96-byte block when track_index is 0..5, or into one 16-bit field
 * (offset 456) of the track's 64-byte block when track_index is 14..17. The data is
 * reached through the object table at 0x80146150 when the player has no handle, and
 * through the handle's object otherwise; in the handle case it also calls
 * profile_coins_commit(handle, track_index).
 *
 * Native: the profile is the note block (ProfileBlock) of the default slot of the player's port, or of the player's handle. The track rows are the
 * 96-byte records of prog_a (coins a halfword at +92 of the row, rows track_index and track_index + 6), the stunt rows the 64-byte records of
 * prog_b (coins at +60 of row track_index - 14); the note holds them big-endian.
 *
 * ROM: 0x800F7C20 (528 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/loaders/nl_core.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "native/nat_profile_rw.h"

void pp_profile_coins_commit(ProfileRef *handle, u8 mode);

#define TRACK_ROW_BYTES 96u
#define TRACK_COINS 92u        /* the coin mask of a track row */
#define STUNT_ROW_BYTES 64u
#define STUNT_COINS 60u        /* the coin mask of a stunt row */

static void coins_or(u8 *coins, u32 mask)
{
    nl_put16(coins, (u16)(nl_be16(coins) | mask));
}

/* the profile of `player` has the coin bit `bit` of the current track (track_index) set */
void pp_track_coin_mark_collected(s32 index, s32 bit)
{
    const PlayerRec *player = &players[NAT_IDX(index, 4)];
    s32 mode = track_index;
    u32 mask;
    ProfileBlock *profile;
    if (gstate & 8)
        return;
    if (mode >= 0 && mode < 6) {
        mask = 1u << (bit & 31);
        if (player->handle_48 == NULL) {
            profile = default_car[NAT_IDX(player->port, 4)].object->next->data;
            coins_or(&profile->prog_a[TRACK_ROW_BYTES * (u32)mode + TRACK_COINS], mask);
            coins_or(&profile->prog_a[TRACK_ROW_BYTES * (u32)(mode + 6) + TRACK_COINS], mask);
        } else if (player->handle_48->object->next != NULL) {
            profile = player->handle_48->object->next->data;
            coins_or(&profile->prog_a[TRACK_ROW_BYTES * (u32)mode + TRACK_COINS], mask);
            coins_or(&profile->prog_a[TRACK_ROW_BYTES * (u32)(mode + 6) + TRACK_COINS], mask);
            pp_profile_coins_commit((ProfileRef *)player->handle_48, (u8)mode);
        }
    } else if (mode >= 14 && mode < 18) {
        mask = 1u << (bit & 31);
        if (player->handle_48 == NULL) {
            profile = default_car[NAT_IDX(player->port, 4)].object->next->data;
            coins_or(&profile->prog_b[STUNT_ROW_BYTES * (u32)(mode - 14) + STUNT_COINS], mask);
        } else {
            profile = player->handle_48->object->next->data;
            coins_or(&profile->prog_b[STUNT_ROW_BYTES * (u32)(mode - 14) + STUNT_COINS], mask);
            pp_profile_coins_commit((ProfileRef *)player->handle_48, (u8)mode);
        }
    }
}

PPRet pp_thunk_track_coin_mark_collected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_track_coin_mark_collected((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_coin_mark_collected = { "track_coin_mark_collected", 0x800F7C20u, "ii", 'v', 32, pp_thunk_track_coin_mark_collected, 'g' };
