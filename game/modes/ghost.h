/*
 * ghost — declarations for the ghost race recording and playback.
 *
 * A ghost is a per-frame input recording replayed through the normal car physics:
 * three parallel byte streams of `cap` frames each in one heap block (observed cap
 * 0x3714 frames, 235 s at 60 Hz). Stream 0 holds gear and flags, stream 1 the steering
 * (signed byte, value * 127) and stream 2 the gas and brake as two 4-bit values.
 * The ghost record, reached through the table at 0x80152698, holds the mode
 * (<0 record, >0 playback, 0 off), the frame time it was recorded at, the buffer
 * pointer, the frame index and the capacity.
 *
 * ROM: 0x800E5D64 (1296 bytes)  ghost_frame
 * ROM: none (C helper)  ghost_record_addr
 */
#ifndef GAMECORE_MODES_GHOST_H
#define GAMECORE_MODES_GHOST_H
#include "../core/core.h"

#define GHOST_SLOT_TABLE   0x80152698u  /* u32[car]                         */
#define GHOST_DISABLE_FLAG 0x80114738u  /* s8: !=0 disables ghost I/O        */
#define GHOST_DT_ADDR      0x8002AFB8u  /* f32 current frame dt (1/60 obs.)  */
#define GHOST_DT_PAL_ADDR  0x80124490u  /* f32 rodata 0.02                    */
#define GHOST_DT_NTSC_ADDR 0x80124494u  /* f32 rodata 1/60                    */
#define GHOST_FRAMECOUNT   0x80143FF4u  /* s32 frame counter                  */
#define GHOST_NOREC_BASE   0x80152907u  /* s8 per car (stride 0x3B8): skip recording */
#define GHOST_CAR_BASE     0x8014A250u
#define GHOST_CAR_STRIDE   0x808u

/* 0x800E5D64 (1296 B). Records (mode<0) or plays back (mode>0) one frame of
 * car `car`'s controls; writes the ghost's dt to *dt_out (an RDRAM address).
 * Playback returns -1/+1 on the frames where a PAL/NTSC-rate ghost must
 * hold/skip (|framecount| % 6 == 2 or % 5 == 2), else 0. */
s32 ghost_frame(s32 car, u32 dt_out);
/* address of the ghost record for `car` (0 if none) */
u32 ghost_record_addr(s32 car);
#endif
