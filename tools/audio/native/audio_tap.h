/*
 * audio_tap.h -- the audio tasks of a headless session as a task file (tools/audio/native/prove.sh).
 *
 * The playable runner includes it (tools/playable/run.c, RUN_AUDIO_TAP=FILE): every audio task the game hands on is written in the task
 * format of tools/audio/rec/tasks.py (magic 'MTSK'; task number, the field it ran in, data_ptr, the SFD count, then chunks: address,
 * length, phase 0, bytes). The chunks are the task's SFD blocks (0xA10 big-endian bytes each, as the RSP reads them) and the sample bytes
 * each voice record names (both pieces of both sources, and the 0x100-byte codebook), so the task can be mixed offline (tapmix.c) without
 * the session's memory. The runner of the native build passes the blocks it encodes from the AudioBlocks of the task; the runner of the
 * reference build passes the bytes of its memory image. `read` gives `n` bytes at a physical address.
 *
 * ROM: none (tool code)
 */
#ifndef TOOLS_AUDIO_NATIVE_AUDIO_TAP_H
#define TOOLS_AUDIO_NATIVE_AUDIO_TAP_H
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define AUDIO_TAP_SFD 0xA10u
#define AUDIO_TAP_MAGIC 0x4B53544Du
#define AUDIO_TAP_NATIVE_SFD 0x007E0000u   /* where the task file of the native build puts its SFD blocks (they have no N64 address) */

typedef void (*AudioTapRead)(uint32_t phys, uint8_t *dst, uint32_t n);

static FILE *audio_tap_file;
static uint32_t audio_tap_count;

static uint32_t audio_tap_be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint16_t audio_tap_be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

/* opens the task file named by RUN_AUDIO_TAP; 0 when the tap is off */
static int audio_tap_open(void)
{
    const char *p = getenv("RUN_AUDIO_TAP");
    if (audio_tap_file || !p || !*p)
        return audio_tap_file != NULL;
    audio_tap_file = fopen(p, "wb");
    if (!audio_tap_file) { fprintf(stderr, "audio_tap: cannot write %s\n", p); exit(2); }
    return 1;
}

static void audio_tap_chunk(uint32_t a, const uint8_t *b, uint32_t n)
{
    uint32_t h[3] = { a, n, 0 };
    fwrite(h, 4, 3, audio_tap_file);
    fwrite(b, 1, n, audio_tap_file);
}

/* one task: `nsfd` SFD blocks (sfd: their bytes, back to back) at data_ptr, run in `field` */
static void audio_tap_task(uint32_t field, uint32_t data_ptr, uint32_t nsfd, const uint8_t *sfd, AudioTapRead read)
{
    static uint8_t buf[0x10000];
    uint32_t nch = nsfd, s, v, k, j;

    if (!audio_tap_open())
        return;
    data_ptr &= 0x1FFFFFFFu;
    for (s = 0; s < nsfd; s++)                 /* the sample chunks first counted: two pieces of two sources and the codebook per voice */
        for (v = 0; v < 32; v++) {
            const uint8_t *vp = sfd + s * AUDIO_TAP_SFD + 0x10 + v * 0x50;
            for (k = 0; k < 2; k++)
                for (j = 0; j < 2; j++)
                    if (audio_tap_be16(vp + 0x24 + 12 * k + 8 + 2 * j) != 0 && (audio_tap_be32(vp + 0x24 + 12 * k + 4 * j) & 0x1FFFFFFFu) + audio_tap_be16(vp + 0x24 + 12 * k + 8 + 2 * j) <= 0x800000u) nch++;
            if (audio_tap_be32(vp + 0x40) != 0 && (audio_tap_be32(vp + 0x40) & 0x1FFFFFFFu) + 0x100 <= 0x800000u) nch++;
        }
    {
        uint32_t h[6] = { AUDIO_TAP_MAGIC, audio_tap_count++, field, data_ptr, nsfd, nch };
        fwrite(h, 4, 6, audio_tap_file);
    }
    for (s = 0; s < nsfd; s++)
        audio_tap_chunk(data_ptr + s * AUDIO_TAP_SFD, sfd + s * AUDIO_TAP_SFD, AUDIO_TAP_SFD);
    for (s = 0; s < nsfd; s++)
        for (v = 0; v < 32; v++) {
            const uint8_t *vp = sfd + s * AUDIO_TAP_SFD + 0x10 + v * 0x50;
            for (k = 0; k < 2; k++)
                for (j = 0; j < 2; j++) {
                    uint32_t a = audio_tap_be32(vp + 0x24 + 12 * k + 4 * j) & 0x1FFFFFFFu;
                    uint32_t n = audio_tap_be16(vp + 0x24 + 12 * k + 8 + 2 * j);
                    if (n == 0 || a + n > 0x800000u) continue;   /* a piece outside RDRAM names no sample bytes (the SFD compare sees the field) */
                    read(a, buf, n);
                    audio_tap_chunk(a, buf, n);
                }
            if (audio_tap_be32(vp + 0x40) != 0 && (audio_tap_be32(vp + 0x40) & 0x1FFFFFFFu) + 0x100 <= 0x800000u) {
                uint32_t a = audio_tap_be32(vp + 0x40) & 0x1FFFFFFFu;
                read(a, buf, 0x100);
                audio_tap_chunk(a, buf, 0x100);
            }
        }
    fflush(audio_tap_file);
}
#endif
