/*
 * pak — declarations for the controller pak (note) layer.
 *
 * Two parts: the game's own pak manager functions (ROM range 0x800A1A60..0x800A4508,
 * all of which call osPfs*), working on the RDRAM mirror at the ROM's addresses; and
 * a host-side reader for libultra PFS images (.mpk) used to check the note layout the
 * game writes. Per-port pak state is 4 x 0x304 bytes at 0x80144030: the OSPfs
 * structure at +0x0C, the game status code at +0x74 and 0x28-byte per-note cache slots
 * from +0x84 (dirty flag, dirty-bitmap length, osPfsFileState copy). The note is
 * identified by game code "NRUE" and company code "5D"; a player note is 0x900 bytes
 * (a 0x810-byte profile rounded up to 9 pages of 256).
 *
 * ROM: 0x800A1E94 (132 bytes)  pak_err_map
 * ROM: 0x800A150C (312 bytes)  pak_str_encode
 * ROM: 0x800A1DD4 (192 bytes)  pak_dirty_mark
 * ROM: 0x800A1C6C (360 bytes)  pak_dirty_next
 */
#ifndef GAMECORE_MODES_PAK_H
#define GAMECORE_MODES_PAK_H
#include "../core/core.h"

/* Per-port pak state, 4 x 0x304 bytes at 0x80144030 (stride from the
 * x*193*4 address arithmetic in every function of the cluster).
 *   +0x0C  OSPfs (libultra, 0x68 bytes) passed to osPfs*
 *   +0x74  s32 game status code (pak_err_map of the last osPfs error)
 *   +0x84 + file*0x28  per-note cache slot: +0x85 s8 dirty, +0x88 u16
 *          dirty-bitmap length in bytes, +0x8C 32-byte osPfsFileState copy */
#define PAK_STATE_BASE   0x80144030u
#define PAK_STATE_STRIDE 0x304u
#define PAK_SLOT_STRIDE  0x28u
#define PAK_CHARTAB_ADDR 0x8011EAECu  /* u16[256]: pak char code -> ASCII */

/* Note identity as written by osPfsAllocateFile in 0x800A2D4C, observed in
 * an emulator-written .mpk (fixtures/pak_create.mpk0): */
#define PAK_GAME_CODE    0x4E525545u  /* "NRUE" */
#define PAK_COMPANY_CODE 0x3544u      /* "5D"   */
#define PAK_PLAYER_NOTE_BYTES 0x900u  /* 9 pages: 0x810-byte profile rounded to 256 */
#define PAK_PROFILE_BYTES     0x810u  /* per-player profile stride @0x8013A028 */

s32  pak_err_map(s32 pfs_err);                       /* 0x800A1E94 */
void pak_str_encode(u32 dst, u32 src, s32 n);        /* 0x800A150C */
void pak_dirty_mark(u32 handle, u32 addr, u32 len, s32 set);          /* 0x800A1DD4 */
s32  pak_dirty_next(u32 handle, u32 len_out, u32 off_out, u32 ptr_out); /* 0x800A1C6C */

/* ---- host PFS image reader (libultra layout) ---- */
typedef struct {
    int  slot;
    u32  game_code;
    u16  company_code;
    u16  start_page;
    u8   status;
    u16  data_sum;
    u8   ext_name[4];
    u8   game_name[16];
    int  npages;
    u8   pages[128];
} PakDirEntry;
/* Parse one 32 KiB pak image: inode table page 1, directory pages 3-4.
 * Returns number of entries written (<= max), -1 on malformed chains. */
int  pak_pfs_list(const u8* pak, PakDirEntry* out, int max);
/* Copy a note's data (following its inode chain). Returns bytes or -1. */
long pak_pfs_read(const u8* pak, const PakDirEntry* e, u8* dst, long cap);
/* ASCII -> pak charset with the ROM table already in the mirror (host helper
 * equivalent to pak_str_encode on a host string). */
void pak_encode_host(const char* s, u8* dst, int n);

#endif
