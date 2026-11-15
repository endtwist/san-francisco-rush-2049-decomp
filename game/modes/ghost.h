/* gamecore/modes/ghost.h — ghost race recording/playback (docs/048).
 *
 * A ghost is a per-frame INPUT recording replayed through the normal car
 * physics: three parallel byte streams of `cap` frames each in one heap block
 * (observed cap 0x3714 = 14100 frames = 235 s at 60 Hz; block size 0xA540 =
 * 3*cap + 4):
 *   stream0[i] = (car+0x731)<<4 | (car+0x732)<<3 | (car+0x730 + 1)   (gear+1 in bits0-2)
 *   stream1[i] = (s8) round_half_away(car.f720 * 127)               (steering)
 *   stream2[i] = (u8)(car.f72C*15 + 0.5) << 4 | (u8)(car.f728*15 + 0.5)  (gas | brake nibbles)
 * car = 0x8014A250 + n*0x808; +0x72C is the gas flag (docs/023).
 *
 * Ghost record (GR) reached via *(0x80152698 + car*4) -> p; **(*p + 0x28):
 *   +0x05 s8  mode: <0 record, >0 playback, 0 off
 *   +0x34 f32 frame dt the ghost was recorded at (1/60 NTSC, 0.02 PAL)
 *   +0x4C u32 buffer pointer (stream0; stream k at +k*cap)
 *   +0x50 u32 frame index
 *   +0x54 u32 cap (frames per stream)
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
