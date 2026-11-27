/*
 * nl_formats.h -- the non-OBJS resource formats as native structs (strings, font metrics, level placement,
 * road, route, MusyX data, songs, samples).
 *
 * Every struct is what the loader builds from a decoded resource file. Pointer members point into other
 * native arrays of the same resource (or into its byte runs), never into emulated memory. Records without
 * pointers come from tools/loaders/layouts.spec (nl_gen.h).
 *
 * "file form" and "final form": the bytes of the resource right after the game's res_load (offsets inside the
 * file) and after the game's own second-stage loader has made them usable (offsets turned into addresses:
 * lang_text_parse for strings, the venue loader for placement, road_data_load for route, audio_init for the
 * sample directory). nl_res_serialize_loaded() gives the first, nl_res_serialize() the second.
 */
#ifndef NL_FORMATS_H
#define NL_FORMATS_H

#include "nl_core.h"
#include "nl_objs.h"
#include "nl_gen.h"

/* ---- strings (ids 0..5) ------------------------------------------------------------------------------ */
/* Six tables: three of string pointers (0, 2, 5) and three of u16 values (1, 3, 4), each preceded by its
 * count; then the string bytes. The u16 tables are padded to an even count. */
typedef struct NlStrings {
    u32          n[6];
    u32          noff[6];   /* file offset of each count word */
    const char **t0;     /* n[0] strings: the text context's g_lang_strs */
    u16         *t1;     /* n[1] values (+1 padding value when odd) */
    const char **t2;     /* n[2] strings: menu_assets.strings */
    u16         *t3;     /* n[3] values */
    u16         *t4;     /* n[4] values */
    const char **t5;     /* n[5] strings */
} NlStrings;
const NlStrings *nl_res_strings(const NlRes *r);

/* ---- font metrics (ids 38..53) --------------------------------------------------------------------- */
typedef struct NlFontMetrics {
    NlFontHdr    hdr;
    NlFontGlyph *glyph;      /* hdr.table_count records */
    u8          *kern;       /* table_count x table_count kerning bytes, NULL when the file has none */
    u32          nkern;       /* kerning bytes */
    u32          kern_origin; /* the original's address of the first kerning row (nat_font.c: a glyph's image word less it is its row's offset) */
} NlFontMetrics;
const NlFontMetrics *nl_res_fontmetrics(const NlRes *r);

/* ---- level placement (ids 120..138) ---------------------------------------------------------------- */
typedef struct NlWorldHead {   /* WHDR entry, 0x14 bytes */
    NlWObj *objs;              /* +0: the first instance record */
    char    name[16];          /* +4 */
} NlWorldHead;

typedef struct NlPlacement {
    NlChunk      *chunks;      /* the chunk table: WHDR WOBJ GTLD GDAT */
    int           nchunks;
    u32           nhead;       /* WHDR: entry count */
    NlWorldHead  *head;
    NlWObj       *wobj;        /* model instances */
    int           nwobj;
    u32          *gtld;        /* indices that the venue setup turns into object pointers at run time */
    int           ngtld;
    NlGCell      *gdat;        /* spatial cells */
    int           ngdat;
} NlPlacement;
const NlPlacement *nl_res_placement(const NlRes *r);

/* ---- road (ids 139..157) --------------------------------------------------------------------------- */
typedef struct NlRoad {
    NlRoadHeader hdr;
    NlRoadSeg   *seg;          /* hdr.count[0] road segments */
    NlRoadNode  *node;         /* [1] quadtree nodes */
    NlRoadPoly  *poly;         /* [2] collision polygons */
    NlRoadVert  *vert;         /* [3] vertices */
    NlRoadMover *mover;        /* [4] movers */
    u8          *vidx;         /* [5] bytes: vertex-index lists (packed, variable length) */
    u8          *polylists;    /* polylist_bytes: poly lists (packed, variable length) */
} NlRoad;
const NlRoad *nl_res_road(const NlRes *r);

/* ---- route (ids 158..182): checkpoint header and the AI path graph ------------------------------------- */
typedef struct NlRoutePath {       /* one of the four AI paths: its 8-byte header and its points */
    NlRoutePathHdr hdr;
    NlRoutePt8    *pts;            /* hdr.count points */
} NlRoutePath;
typedef struct NlRoute {
    s16            gate_hdr[6];    /* the 812-byte checkpoint header: limit, three selections, count (+8), +10 */
    s16            gate_sec[10][40];   /* ten 80-byte checkpoint records (flags +28, timers +30 / +32) */
    NlRouteNet     net;            /* +812: counts; the two address words are stale values the authoring tool left */
    NlRouteSection *sec;           /* net.sections records */
    NlRoutePt6   **sec_points;     /* per section: its points (the address road_data_load stores in the record) */
    u16            count2;         /* the u16 after the section records */
    NlRoutePt6    *net_points;     /* net.point_count points */
    NlRoutePath    path[4];
} NlRoute;
const NlRoute *nl_res_route(const NlRes *r);

/* ---- MusyX (ids 6..8) --------------------------------------------------------------------------------- */
typedef struct NlSdir {            /* id 8: the sample directory */
    NlSdirEnt *ent;
    int        nent;               /* entries before the 0xFFFF terminator */
    int        registered;         /* dataInsertSDir has run: the reference counts were reset */
} NlSdir;
typedef struct NlProjGroup {
    NlProjGroupHdr hdr;
    u32            file_off;       /* byte offset of the group in the file */
    u32            off[8];         /* the offsets after the header, relative to group + 8 */
    int            noff;           /* 8 for a song group, 6 for an SFX group */
    u16            sfx_z;          /* SFX groups: the table is a u16 count (nsfx), this u16, then the entries */
    NlProjSfx     *sfx;
    int            nsfx;
} NlProjGroup;
typedef struct NlProj {            /* id 6: the project: 16 groups */
    NlProjGroup *grp;
    int          ngrp;
} NlProj;
typedef struct NlPoolObj {
    NlPoolObjHdr hdr;
    NlMacroCmd  *cmd;              /* (size - 8) / 8 commands */
    int          ncmd;
} NlPoolObj;
typedef struct NlPool {            /* id 7: sound macros and tables */
    u32         off[4];            /* macros, tables, keymaps, layers */
    int         nmacro;            /* the first nmacro objects are macros, the rest tables */
    NlPoolObj  *obj;
    int         nobj;
} NlPool;
const NlSdir *nl_res_sdir(const NlRes *r);
/*
 * sndPushGroup, native: the sample part. Registers the directory on the first push (every reference count
 * becomes 0), then takes a reference on each sample the group lists (an id list ended by 0xFFFF in the project
 * file). A sample's first reference sets its cartridge address to `base` + its offset (0xB0000000 | pool rom
 * offset: what audio_init passes through hwTransAddr). Returns 0 when the project has no such group.
 */
int nl_audio_push_group(NlRes *sdir, const NlRes *proj, u16 group_id, u32 base);
const NlProj *nl_res_proj(const NlRes *r);
const NlPool *nl_res_pool(const NlRes *r);

/* ---- songs (ids 10..21) ---------------------------------------------------------------------------- */
typedef struct NlSongTrack {
    NlSongSeg *seg;                /* segments up to and including the terminator (a negative region: -2, or -1 in songs 10 and 11) */
    int        nseg;
} NlSongTrack;
typedef struct NlSong {
    NlSongHdr    hdr;
    void       **track_slot;       /* 64 pointers: the first segment of each track, NULL for an unused slot */
    NlSongTrack  track[64];
    u32          nregion;
    NlSongRegionHdr **region;      /* the region index: each region's header (its event stream follows in the byte runs) */
    u8          *chan_map;         /* 64 bytes: track -> MIDI channel */
} NlSong;
const NlSong *nl_res_song(const NlRes *r);

/* ---- samples (id 9) -------------------------------------------------------------------------------- */
/* Never resident: the audio engine streams from the cartridge range. The native form is the extent only. */
typedef struct NlSamples { u32 size; const u8 *bytes; } NlSamples;
const NlSamples *nl_res_samples(const NlRes *r);

#endif
