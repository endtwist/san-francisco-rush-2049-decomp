/*
 * musyx_data.h — parsers for the MusyX data Rush 2049 ships.
 *
 * Readers for the data files the MusyX synth consumes: the sample directory
 * (sdir), the project file (proj: groups and SFX tables), the macro pool, and
 * the song files (tracks, regions, note/controller/program events). These are
 * data-format readers, not game functions: the CPU-side MusyX synth that uses
 * the data (boot segment ~0x8000F680..0x800277D0, entered per audio frame
 * through snd_audio_frame) is separate code.
 *
 * Library: MusyX v1 data formats (no ROM function; host-side readers)
 * ROM: none (C helper)
 */
#ifndef GAMECORE_AUDIO_MUSYX_DATA_H
#define GAMECORE_AUDIO_MUSYX_DATA_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ROM file indices (ROM file table @0x8011B5BC). */
enum {
    RUSH_FILE_MUSYX_PROJ = 6,
    RUSH_FILE_MUSYX_POOL = 7,
    RUSH_FILE_MUSYX_SDIR = 8,
    RUSH_FILE_MUSYX_SAMP = 9,
    RUSH_FILE_SONG_FIRST = 10,   /* song n = file 10 + n (current_song @0x80110240) */
    RUSH_NUM_SONGS = 12
};

/* sdir entry, 0x1C bytes BE in ROM */
typedef struct {
    u16 id;
    u32 offset;        /* into samp: codebook (0x100) then ADPCM blocks */
    u8  base_key;      /* MIDI key the sample plays at natively (60) */
    u16 rate;          /* Hz */
    u8  format;        /* 3 = MusyX ADPCM (only format used) */
    u32 num_samples;
    u32 loop_start;
    u32 loop_length;   /* 0 = one-shot */
} MusyxSampleInfo;

#define MUSYX_SDIR_ENTRY_BYTES 0x1C

/* Parse until id 0xFFFF. Returns entry count (<= max), -1 on truncation. */
int musyx_sdir_parse(const u8* sdir, u32 len, MusyxSampleInfo* out, int max);

/* ---- proj (ROM file 6) ---------------------------------------------------
 * groups: u32 length, u16 id, u16 type (0 song, 1 sfx), then offsets
 * relative to group+8 (song: 8, sfx: 6). */
enum { MUSYX_GROUP_SONG = 0, MUSYX_GROUP_SFX = 1 };
typedef struct {
    u16 id, type;
    u32 offset, length;
    u32 off[8];        /* absolute offsets into proj: macroIds, samplIds,
                          tableIds, keymapIds, layerIds, then song: page,
                          drum, midiSetup | sfx: sfxTable */
} MusyxGroup;

typedef struct {
    u16 id;            /* SFX id the game triggers */
    u16 object;        /* sound macro id (pool) */
    u8  priority, max_voices, velocity, pan, key;
    u32 entry_offset;  /* offset of the 12-byte entry in proj */
} MusyxSfx;

/* Returns group count (<= max stored), -1 on structural error. */
int musyx_proj_groups(const u8* proj, u32 len, MusyxGroup* out, int max);
/* SFX entries of an SFX group: returns count (<= max stored), -1 if the
 * table does not end exactly at the group end. */
int musyx_proj_sfx(const u8* proj, u32 len, const MusyxGroup* g, MusyxSfx* out, int max);

/* ---- pool (ROM file 7) ----------------------------------------------------
 * header: u32 macros, tables, keymaps, layers; objects: u32 size, u16 id,
 * u16 0, body. Sound macro body = 8-byte commands; opcode = low byte of the
 * first big-endian word (structurally verified: every macro ends with
 * opcode 0x00 and has exactly one 0x10). Macro semantics are not interpreted. */
/* Find sound macro `id`: returns command count, *cmds -> first command;
 * -1 if absent. */
int musyx_pool_macro(const u8* pool, u32 len, u16 id, const u8** cmds);
/* Sample id started by the macro's opcode-0x10 command (bits 8..23 of
 * word 0), or -1. */
int musyx_macro_start_sample(const u8* cmds, int ncmds);

/* ---- songs --------------------------------------------------------------*/
enum { MUSYX_EV_NOTE = 0, MUSYX_EV_CC = 1, MUSYX_EV_PROGRAM = 2 };

typedef struct {
    u32 tick;          /* absolute (segment start + region-relative) */
    u8  type;          /* MUSYX_EV_* */
    u8  a;             /* note: key   | cc: controller | program: program */
    u8  b;             /* note: velocity | cc: value */
    u16 length;        /* note length in ticks */
    s16 region;        /* region index the event came from */
    u32 rtick;         /* region-local tick (sum of deltas up to this event) */
    u32 next_off;      /* song byte offset of the delta that follows the
                        * event = where the game's per-track read pointer
                        * sits after consuming it */
} MusyxSongEvent;

typedef struct {
    const u8* data;
    u32 len;
    u32 track_index_off, region_index_off, chan_map_off, tempo_table_off;
    u32 tempo_raw;     /* header +0x10, raw (units unverified) */
    u32 num_regions;
} MusyxSong;

/* Returns 0 ok, <0 if the header is not a MusyX song as seen in Rush. */
int musyx_song_open(MusyxSong* s, const u8* data, u32 len);

/* MIDI channel for track t (0..63), 0xFF if unused. */
u8 musyx_song_track_channel(const MusyxSong* s, int t);

/* 1 if track t has data. */
int musyx_song_track_present(const MusyxSong* s, int t);

/* Decode all events of track t (all its region segments, in order) into
 * out[0..max). Returns the event count (may exceed max: only max stored),
 * or <0 on a structural error (bad region header, stream overrun, or a
 * region that does not end exactly where the next data block begins).
 * *end_tick (optional) receives the track's terminating segment tick. */
int musyx_song_track_events(const MusyxSong* s, int t, MusyxSongEvent* out, int max,
                            u32* end_tick);

/* Song byte offset of region r's data block (its 12-B header), 0 if out of range. */
u32 musyx_song_region_offset(const MusyxSong* s, u32 r);

/* Region indices of track t's segments, in order (terminator excluded).
 * Returns the count (may exceed max), or <0 on overrun. */
int musyx_song_track_regions(const MusyxSong* s, int t, s16* out, int max);

#ifdef __cplusplus
}
#endif
#endif
