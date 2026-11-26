/* tools/audio/native/tapmix.c -- mix a task file of the audio tap (audio_tap.h, tasks.py format) with the game's mixer (game/audio/mixer.c)
 * into an N64-rate (22047 Hz) stereo s16 WAV: every task's SFD blocks rendered in order, the sample bytes taken from the task's chunks.
 *
 *   tapmix TASKS.bin OUT.wav [interp: 0 cubic (default) | 1 sinc]
 *
 * The same program mixes the task file of the native build and the one of the reference build, so a difference of the two WAVs is a
 * difference of the SFD blocks or of the sample bytes the engines handed on. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "../sfd_ram.h"

static void wav_hdr(FILE *f, uint32_t frames, uint32_t rate)
{
    uint32_t data = frames * 4, v;
    uint16_t h;
    fwrite("RIFF", 1, 4, f); v = 36 + data; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); h = 1; fwrite(&h, 2, 1, f); h = 2; fwrite(&h, 2, 1, f);
    fwrite(&rate, 4, 1, f); v = rate * 4; fwrite(&v, 4, 1, f); h = 4; fwrite(&h, 2, 1, f);
    h = 16; fwrite(&h, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
}

int main(int argc, char **argv)
{
    static uint8_t chunk[1 << 20];
    FILE *f, *w;
    uint8_t *ram;
    GcMixer m;
    uint32_t frames = 0, tasks = 0;

    if (argc < 3) { fprintf(stderr, "usage: tapmix TASKS.bin OUT.wav [interp]\n"); return 2; }
    f = fopen(argv[1], "rb");
    w = fopen(argv[2], "wb");
    if (!f || !w) { perror("tapmix"); return 2; }
    ram = calloc(1, 0x800000);
    sfd_ram_use(ram);
    gc_mixer_init(&m, 0, argc > 3 ? atoi(argv[3]) : GC_MIX_INTERP_CUBIC);
    wav_hdr(w, 0, 22047);
    for (;;) {
        uint32_t h[6], c;
        float out[2 * 8192];
        int n;

        if (fread(h, 4, 6, f) != 6) break;
        if (h[0] != 0x4B53544Du) { fprintf(stderr, "tapmix: bad magic at task %u\n", tasks); return 2; }
        for (c = 0; c < h[5]; c++) {
            uint32_t ch[3];
            if (fread(ch, 4, 3, f) != 3 || ch[1] > sizeof chunk || fread(chunk, 1, ch[1], f) != ch[1]) { fprintf(stderr, "tapmix: short file\n"); return 2; }
            if ((ch[0] & 0x7FFFFF) + ch[1] <= 0x800000) memcpy(ram + (ch[0] & 0x7FFFFF), chunk, ch[1]);
        }
        n = sfd_ram_render_task(&m, ram, h[3], h[4], out, 8192);
        for (int i = 0; i < 2 * n; i++) {
            double y = out[i] * 32768.0;
            int16_t q = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : lrint(y));
            fwrite(&q, 2, 1, w);
        }
        frames += (uint32_t)n;
        tasks++;
    }
    fseek(w, 0, SEEK_SET);
    wav_hdr(w, frames, 22047);
    fclose(w);
    printf("tapmix %s: %u tasks, %u frames (%.1f s)\n", argv[1], tasks, frames, frames / 22047.0);
    return 0;
}
