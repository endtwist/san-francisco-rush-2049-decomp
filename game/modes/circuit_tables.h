/*
 * circuit_tables.h -- the circuit tables indexed by a circuit mode of 0..7.
 *
 * A circuit's mode is the 3-bit index field of a circuit code (circuit_code_apply), stored as byte 8 of the race record (race_record_begin) and
 * read back by circuit_session_rebuild. The circuit select only makes the modes 0..3, but a typed code may carry 4..7 when its other fields
 * pass the checks (mode 5: limit 4, mode 6: limit 7, mode 7: limit 9). The original indexes its four-entry tables with the mode and so reads
 * the record that follows each table in the data segment, which holds, in this order, place_points[6], circuit_mode[4], circuit_fog_roll_max[4],
 * circuit_wind_roll_max[4], circuit_difficulty[4] and skill_rows[5]. These functions give the words the original reads for a mode of 0..7, from
 * the record that holds them. The tables are data-segment records no code writes (the access trace has no writer from place_points to skill_rows);
 * the words of circuit_fog_roll_max / circuit_wind_roll_max are 0, 4, 7, 9 / 0, 1, 2, 2 and their high halves 0, so the word of an entry is
 * its low half (the member the native record keeps).
 *
 * ROM: none (C header)
 */
#ifndef GC_CIRCUIT_TABLES_H
#define GC_CIRCUIT_TABLES_H
#include "native/types.h"
#include "native/nat_idx.h"

/* the track count of mode m (circuit_mode[m].track_count): for 4..7 the word of circuit_fog_roll_max[m - 4] */
static inline s32 circuit_mode_track_count(u32 m)
{
    if (m < 4)
        return circuit_mode[m].track_count;
    return (s32)circuit_fog_roll_max[nat_idx((s32)m - 4, 4)].lo;
}

/* the fog roll bound of mode m (the low half of circuit_fog_roll_max[m]): for 4..7 the low half of circuit_wind_roll_max[m - 4] */
static inline u16 circuit_fog_roll_bound(u32 m)
{
    if (m < 4)
        return circuit_fog_roll_max[m].lo;
    return circuit_wind_roll_max[nat_idx((s32)m - 4, 4)].lo;
}

/* the wind roll bound of mode m (the low half of circuit_wind_roll_max[m]): for 4..7 the low half of circuit_difficulty[m - 4] */
static inline u16 circuit_wind_roll_bound(u32 m)
{
    if (m < 4)
        return circuit_wind_roll_max[m].lo;
    return (u16)circuit_difficulty[nat_idx((s32)m - 4, 4)];
}

/* the difficulty of mode m (circuit_difficulty[m]): for 4..7 the first four words of skill_rows[0] */
static inline s32 circuit_mode_difficulty(u32 m)
{
    if (m < 4)
        return circuit_difficulty[m];
    return skill_rows[0].skill[nat_idx((s32)m - 4, 4)];
}

/* clears the use count of track i, 0..8: track_use_count has 8 entries, and the original's ninth byte (a mode 7 circuit of nine tracks) is the
 * first byte of the word that follows it, the most significant byte of car_effect_recs[0].handle (big-endian) */
static inline void circuit_track_use_clear(u32 i)
{
    if (i < 8)
        track_use_count[i] = 0;
    else if (i == 8)
        car_effect_recs[0].handle = (s32)((u32)car_effect_recs[0].handle & 0x00FFFFFFu);
    else
        pp_fault("circuit_track_use_clear: track index past the ninth", i);
}
#endif
