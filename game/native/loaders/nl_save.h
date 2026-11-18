/*
 * nl_save.h -- Controller Pak save data as native structs: the player profile and ghost saves; the block checksum.
 *
 * The pak file system itself (libultra PFS: notes, pages) stays in the pak layer; these loaders take the bytes of
 * one note (what pak_note_load puts in memory) and give back typed data.
 *
 * ROM: 0x800B466C pak_block_checksum, 0x800CCEFC profile_load / 0x800C7818 pak_note_check_repair (the block list),
 *      0x800CBE08 ghost_load_inflate.
 */
#ifndef NL_SAVE_H
#define NL_SAVE_H

#include "nl_core.h"
#include "nl_gen.h"

/* pak_block_checksum: folds the bytes, the operation chosen by the low three bits of each byte */
u32 nl_pak_block_checksum(const u8 *p, size_t n);

#define NL_PROFILE_SIZE 0x810

typedef struct NlProfile {
    NlProfHead    head;          /* +0x00: header checksum, version (0x10), name, general options, control config, mode */
    NlProfMode20  m_race;        /* +0x48: modes 0..3 */
    NlProfMode16  m_battle;      /* +0x5C: mode 6 */
    NlProfMode20  m_stunt;       /* +0x6C: mode 4 */
    NlProfMode12  m_other;       /* +0x80: mode 5 */
    NlProfTrack   track[12];     /* +0x8C: best times, mileage, coins of tracks 0..5 and 19..24 */
    NlProfStunt   stunt[4];      /* +0x50C */
    NlProfBattle  battle[8];     /* +0x60C */
    NlProfOther   other;         /* +0x66C */
    NlProfCircuit circuit[4];    /* +0x684 */
    NlProfSession session;       /* +0x6F4 */
    NlProfCar     car[13];       /* +0x740: per-car set-up */
} NlProfile;

int    nl_profile_parse(NlProfile *p, const u8 *image, size_t n);     /* 0 ok, -1 if shorter than 0x810 */
size_t nl_profile_serialize(const NlProfile *p, u8 *out, size_t cap); /* the 0x810 bytes, 0 if cap is short */
/* Checks the version byte and every block's stored checksum (the list pak_note_check_repair walks). Returns the
 * number of bad blocks; *version_ok = 0 when the version byte is not 0x10. */
int    nl_profile_check(const NlProfile *p, int *version_ok, char *which, size_t nwhich);   /* which: names of the bad blocks */

/* a ghost save: the 88-byte block header, then a DEFLATE stream (the frames, three bytes per frame) */
typedef struct NlGhost {
    NlGhostHdr  hdr;
    u8         *packed;          /* hdr.csize bytes */
    u8         *frames;          /* the inflated stream, nframes_bytes long */
    size_t      nframes_bytes;
    u32         count;           /* nframes_bytes / 3 */
} NlGhost;

/* Parses a ghost note block of n bytes and inflates its frames. 0 ok; -1 short or wrong format byte; -2 inflate failed. */
int  nl_ghost_load(NlGhost *g, const u8 *note, size_t n);
void nl_ghost_free(NlGhost *g);

#endif
