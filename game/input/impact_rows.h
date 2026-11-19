/*
 * impact_rows.h -- the per-player impact and scrape state of the car sounds, as car_impact_feedback uses it.
 *
 * The N64 keeps it in six tables indexed by player: the impact points (5 of 24 bytes, 120 bytes a player, from 0x80140808), the
 * scrape state (a halfword each, 0x80140A08), the scrape sound handle (0x80140AE0), the scrape timer (0x80140B10), the impact
 * sound timer (0x80140BE0) and the collision sound timer (0x80142518). The native model cuts them into unrelated placeholder
 * blocks (one home per byte, overlapping blocks), so no array of it covers a table. The function takes one player's state as the
 * typed shape below; the registry thunk reads it from the state and writes the changed words back. The shape is replaced by the
 * model's own record type and the thunk side goes when the model keeps the tables whole.
 */
#ifndef IMPACT_ROWS_H
#define IMPACT_ROWS_H
#include "pp_rt.h"

typedef struct ImpactPoint {    /* 24 bytes: one corner (0..3) or the centre (4) */
    f32 force;                  /* +0 */
    f32 vector[3];              /* +4 */
    f32 timestamp;              /* +16 */
    s32 flag;                   /* +20 */
} ImpactPoint;

typedef struct ImpactRow {      /* 120 bytes */
    ImpactPoint point[5];
} ImpactRow;

typedef struct ImpactPlayer {
    ImpactRow row;
    s16 scrape_state;           /* 0 none, 1..3 one-shot scrape, 4..6 looping scrape */
    s32 snd_handle;             /* the looping scrape sound, -1 none */
    f32 scrape_time;
    f32 hit_time;
    f32 kind_time;
} ImpactPlayer;

#endif
