/*
 * race_replay_step — replay stream reader and recorder, one player per call.
 *
 * Called by the sim step for each local player in game mode 2. It writes the tick
 * length to *dt_out first. It returns 0 normally, -1 to skip this player this tick,
 * or 1 to step the car a second time this tick (the stream was recorded at a
 * different rate). The stream record comes from the player's ghost bind: its mode (negative
 * records, positive plays back), tick length, and three byte
 * planes of gear and flags, steer, and gas and brake. A 50 Hz stream skips every
 * sixth tick; a 30 Hz stream steps twice every fifth. A finished (locked) car is
 * not recorded.
 *
 * ROM: 0x800E5D64 (1296 bytes)
 * Native: the stream record is the ghost block of the bind (ghost_binds[player].slot -> entry -> image -> header, GhostHeader: loaded is the mode,
 * tick_len the tick length, offset the stream buffer, head the position, tail the length), the car is cars[player] (its control words steer, gas,
 * brake_728, gear_730 and the two button bytes) and game_car[player]. dt_out is the float the caller owns. A bind with no entry, image or block is
 * a record of zero bytes: mode 0, nothing to do. The stream buffer is the samples block of the ghost (a heap payload without a native object): its
 * bytes are read and written through the state word that holds them.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"

s32 race_replay_step(s32 player, f32 *dt_out);

/* |ticks| mod m == 2 (the ROM: negu, div, mfhi; |INT_MIN| stays INT_MIN) */
static int tick_phase2(s32 m)
{
    s32 t = framecount;
    s32 a = t < 0 ? (s32)(0u - (u32)t) : t;

    return pp_rem_s32(a, m) == 2;
}

/* the stream record of a player's bind, NULL when the bind leads nowhere */
static GhostHeader *stream_record(const PakEntrySlot *bind)
{
    PakEntry *entry;
    GhostHandle *image;

    if (bind == NULL || bind->entry == NULL)
        return NULL;
    entry = bind->entry;
    image = ghost_image(entry);
    if (image == NULL || image->header == NULL)
        return NULL;
    return ghost_header(entry);
}

/* byte i of the stream buffer (big-endian state word, byte 0 the high byte) */
static u8 stream_get(const GhostHeader *rec, u32 i)
{
    u32 a = nat_map_n64(rec->offset) + i;

    return (u8)(nat_peek_u32(a & ~3u) >> (24 - 8 * (a & 3u)));
}

static void stream_put(const GhostHeader *rec, u32 i, u8 v)
{
    u32 a = nat_map_n64(rec->offset) + i;
    u32 shift = 24 - 8 * (a & 3u);
    u32 w = nat_peek_u32(a & ~3u);

    nat_poke_u32(a & ~3u, (w & ~(0xFFu << shift)) | ((u32)v << shift));
}

s32 race_replay_step(s32 player, f32 *dt_out)
{
    GhostHeader *rec;
    Car *car;
    s32 mode;

    *dt_out = tick_len;
    if (disable_flag != 0)
        return 0;
    rec = stream_record(NAT_AT(ghost_binds, player).slot);
    if (rec == NULL)
        return 0;
    mode = rec->loaded;
    if (mode == 0)
        return 0;
    car = &NAT_AT(cars, player);

    if (mode > 0) {                                   /* playback */
        f32 rate;
        u32 pos;

        *dt_out = rec->tick_len;
        rate = rec->tick_len;
        if (tick_len != rate && dt_pal_addr == rate && tick_phase2(6))
            return -1;
        pos = rec->head;
        if (rec->tail == pos) {                         /* end of stream: neutral controls */
            car->flagA = 0;
            car->flagB = 0;
            car->steer = 0.0f;
            car->gas = 0.0f;
            car->brake_728 = 0.0f;
        } else {
            u32 n;

            car->gear_730 = (s8)((stream_get(rec, pos) & 7) - 1);
            car->flagA = (s8)((stream_get(rec, rec->head) & 8) >> 3);
            car->flagB = (s8)((stream_get(rec, rec->head) & 0x10) >> 4);
            n = rec->tail;
            car->steer = (f32)(s8)stream_get(rec, rec->head + n) / 127.0f;
            n = rec->tail;
            car->gas = (f32)(stream_get(rec, rec->head + n + n) >> 4) / 15.0f;
            n = rec->tail;
            car->brake_728 = (f32)(stream_get(rec, rec->head + n + n) & 15) / 15.0f;
            rec->head = rec->head + 1;
        }
        rate = rec->tick_len;
        if (tick_len != rate && dt_ntsc_addr == rate && tick_phase2(5))
            return 1;
        return 0;
    } else {                                          /* record (mode < 0): not once the car has finished, not past the end */
        u32 pos;
        u32 n;
        f32 st;
        f32 r;
        u32 brake;
        u32 gas;

        if (NAT_AT(game_car, player).place_locked_EF != 0)
            return 0;
        pos = rec->head;
        if (!(pos < rec->tail))
            return 0;
        stream_put(rec, pos, (u8)(((u32)car->flagB << 4) | (u32)(car->gear_730 + 1) | ((u32)car->flagA << 3)));
        st = car->steer * 127.0f;
        r = st < 0.0f ? car->steer * 127.0f - 0.5f : car->steer * 127.0f + 0.5f;
        n = rec->tail;
        stream_put(rec, rec->head + n, (u8)pp_f2i_s32(r));
        n = rec->tail;
        brake = pp_f2i_u32(car->brake_728 * 15.0f + 0.5f) & 0xFFu;
        gas = pp_f2i_u32(car->gas * 15.0f + 0.5f);
        stream_put(rec, rec->head + n + n, (u8)(brake | (gas << 4)));
        rec->head = rec->head + 1;
        return 0;
    }
}

PPRet pp_thunk_race_replay_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)race_replay_step((s32)a[0].v.i, (f32 *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_race_replay_step = { "ghost_frame", 0x800E5D64u, "ii", 'i', 32, pp_thunk_race_replay_step, 'h' };
