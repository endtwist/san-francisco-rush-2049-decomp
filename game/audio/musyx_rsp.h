/*
 * musyx_rsp.h — CPU to RSP interface of the MusyX v1 audio task, as found in
 * the N64 main memory.
 *
 * The OSTask (type 2, M_AUDTASK) is at 0x80155248, with a copy at 0x800382F8:
 *   ucode_boot 0x80027DD0 (0xD0 bytes), ucode 0x8002A050 (0x1000 bytes),
 *   ucode_data 0x8002E210 (0x800 bytes), data_ptr 0x801A9260 and data_size = 2
 *   (the number of SFD blocks per task).
 * data_ptr points to MusyxSfd[data_size], each 0x10 + 32 * 0x50 = 0xA10 bytes.
 * For every voice that plays, adpcm_table points to a 0x100-byte codebook copied
 * from ROM file 9 and catsrc[].ptr to 0x600-byte sample cache lines holding that
 * sample's ROM bytes. out_ptr (non-zero on the last voice processed) points to
 * one of 8 AI DAC buffers at 0x801A6D20 + n * 0x300 (192 stereo s16 frames), the
 * addresses the AI DMA registers are pointed at.
 *
 * Voice field names follow mupen64plus-rsp-hle's musyx.c. Fields marked [v] are
 * confirmed against Rush's data; the others only fix the layout (the mixer that
 * reads them runs on the RSP and is not ported). All fields are big-endian in
 * main memory; the structs describe the layout and are accessed through byte offsets,
 * never by host-endian casts.
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_AUDIO_MUSYX_RSP_H
#define GAMECORE_AUDIO_MUSYX_RSP_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MUSYX_TASK_ADDR        0x80155248u
#define MUSYX_SFD_VOICES       32
#define MUSYX_VOICE_BYTES      0x50
#define MUSYX_SFD_BYTES        (0x10 + MUSYX_SFD_VOICES * MUSYX_VOICE_BYTES)
#define MUSYX_AI_BUF_FIRST     0x801A6D20u
#define MUSYX_AI_BUF_BYTES     0x300u     /* 192 frames x L,R s16 */
#define MUSYX_AI_BUF_COUNT     8

typedef struct {
    u32 ptr1, ptr2;    /* [v] ptr1: sample bytes in a cache line */
    u16 size1, size2;  /* bytes */
} MusyxCatSrc;

typedef struct {
    u16 env_begin[8];           /* 0x00 */
    u16 env_step[8];            /* 0x10 */
    u16 pitch_q16;              /* 0x20 */
    u16 pitch_shift;            /* 0x22 */
    MusyxCatSrc catsrc[2];      /* 0x24 [v] */
    u8  adpcm_frames[2];        /* 0x3C (0 -> PCM16 voice; Rush: always ADPCM) */
    u8  skip_samples[2];        /* 0x3E */
    u32 adpcm_table;            /* 0x40 [v] codebook pointer */
    u32 out_ptr;                /* 0x44 [v] AI buffer, non-zero ends the voice list */
    u16 end_point;              /* 0x48 */
    u16 restart_point;          /* 0x4A */
    u16 u4c, u4e;               /* 0x4C */
} MusyxVoice;

typedef struct {
    u16 voice_count;            /* 0x00 */
    u16 sfx_index;              /* 0x02 */
    u32 voice_mask;             /* 0x04 */
    u32 state_ptr;              /* 0x08 (0x801ACF20 in Rush) */
    u32 sfx_ptr;                /* 0x0C delay-effect params (0 = none) */
    MusyxVoice voice[MUSYX_SFD_VOICES]; /* 0x10 */
} MusyxSfd;

GC_ASSERT_OFFSET(MusyxVoice, pitch_q16, 0x20);
GC_ASSERT_OFFSET(MusyxVoice, catsrc, 0x24);
GC_ASSERT_OFFSET(MusyxVoice, adpcm_frames, 0x3C);
GC_ASSERT_OFFSET(MusyxVoice, adpcm_table, 0x40);
GC_ASSERT_OFFSET(MusyxVoice, out_ptr, 0x44);
GC_ASSERT_OFFSET(MusyxVoice, end_point, 0x48);
GC_ASSERT_SIZE(MusyxVoice, MUSYX_VOICE_BYTES);
GC_ASSERT_OFFSET(MusyxSfd, voice, 0x10);
GC_ASSERT_SIZE(MusyxSfd, MUSYX_SFD_BYTES);

#ifdef __cplusplus
}
#endif
#endif
