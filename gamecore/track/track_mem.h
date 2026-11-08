/* track_mem.h — minimal RDRAM mirror used by the track subsystem.
 *
 * The decompiled track code operates on game memory by N64 virtual address
 * (0x80000000-based, big-endian), exactly like the ROM does, so the same code
 * can run against a de-swapped RDRAM dump (validation) or against the core
 * workstream's live 8 MB mirror (integration).
 *
 * This is deliberately tiny and self-contained so the track workstream does
 * not depend on gamecore/core while the core agent is still writing it. On
 * integration, point trk_mem_attach() at the core mirror's base pointer.
 *
 * Out-of-range accesses abort loudly (they mean a decomp bug or a missing
 * fixture page, never something to paper over).
 */
#ifndef TRACK_MEM_H
#define TRACK_MEM_H

#include <stdint.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef float    f32;

#define TRK_RDRAM_BASE 0x80000000u
#define TRK_RDRAM_SIZE 0x00800000u

/* Attach an 8 MB big-endian (de-swapped) RDRAM image. */
void trk_mem_attach(u8 *image);
u8  *trk_mem_image(void);

/* Optional 4 KB-page touch map (used to cut minimal fixtures). */
void trk_mem_track_touches(int on);
int  trk_mem_page_touched(u32 page_index);

u8   trk_r8(u32 va);
u16  trk_r16(u32 va);
s16  trk_rs16(u32 va);
u32  trk_r32(u32 va);
f32  trk_rf(u32 va);
void trk_w8(u32 va, u8 v);
void trk_w16(u32 va, u16 v);
void trk_w32(u32 va, u32 v);
void trk_wf(u32 va, f32 v);

/* Load an 8 MB RDRAM dump; deswap=1 reverses every 4-byte word
 * (mupen64plus raw dumps), deswap=0 for *_true / *_ds images. Returns a
 * malloc'd image or NULL. */
u8 *trk_load_rdram(const char *path, int deswap);
/* Load a page fixture (see tools/track/README.md) into a zeroed 8 MB image. */
u8 *trk_load_pages(const char *path);
int trk_save_pages(const char *path, const u8 *image);

#endif
