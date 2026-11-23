/* tools/audio/app/appaudio.c — the app's race path headless (Rush2049-Mac gcb.c, unchanged), for the audio lane.
 *
 *   appaudio RESOURCES VENUE TICKS [WAV]
 *
 * gcb_resources_init(RESOURCES) (cartridge reads), the game's own start of VENUE (gcb_boot_quickstart, car 0: venue index 0-5 TRACK 1-6, 6-13
 * BATTLE 1-8, 14-17 STUNT 1-4, 18 OBSTACLE 1), then TICKS VI fields after the first race frame with the pad holding A (gas) from tick 30.
 * The audio tasks the booted game starts on the RSP go to the mixer (gcb_audio_*): every tick the 48 kHz output the app would play is drained.
 * Reports the fault guard's count and last message, audio tasks, the output frames, peak and clipped samples, and (WAV) writes the output.
 * APPAUDIO_GAS=0 holds no button.
 * (The older snapshot loads, the sound-thread attach proposal and the per-voice trace of this tool are gone: the audio engine is native state,
 * the thread runs inside the boot; the per-voice view is tools/audio/boot/bootaudio.) */
#include "gcb_drive.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void wav_hdr(FILE *f, unsigned frames)
{
    unsigned data = frames * 4, v;
    fwrite("RIFF", 1, 4, f); v = 36 + data; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    unsigned short s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    v = 48000; fwrite(&v, 4, 1, f); v = 48000 * 4; fwrite(&v, 4, 1, f);
    s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: appaudio RESOURCES VENUE TICKS [WAV]\n"); return 2; }
    int venue = atoi(argv[2]);
    long ticks = atol(argv[3]);
    gcb_audio_init(48000.0, 1);
    if (gd_open(argv[1], venue, 0) != 0) { fprintf(stderr, "start failed\n"); return 1; }
    if (gd_run_until_state(GD_STATE_RACE_FRAME, 3000) < 0) { fprintf(stderr, "no race frame within 3000 fields\n"); return 1; }
    FILE *w = argc > 4 ? fopen(argv[4], "wb") : NULL;
    if (w) wav_hdr(w, 0);
    const char *g = getenv("APPAUDIO_GAS");
    int gas = !(g && g[0] == '0');
    static float buf[2 * 4096];
    unsigned frames = 0; double peak = 0; long clip = 0;
    long f0 = gcb_fault_count();
    for (long t = 0; t < ticks; t++) {
        gcb_set_pad(0, (gas && t >= 30) ? 0x8000 : 0, 0, 0);
        gd_tick(1);
        int k;
        while ((k = gcb_audio_buffered()) > 0) {
            if (k > 4096) k = 4096;
            int got = gcb_audio_render(buf, k);
            for (int i = 0; i < 2 * got; i++) {
                float v = buf[i]; double a = fabs(v);
                if (a > peak) peak = a;
                if (a > 1.0) clip++;
                if (w) { float c = v > 1 ? 1 : (v < -1 ? -1 : v); short s = (short)lrintf(c * 32767.0f); fwrite(&s, 2, 1, w); }
            }
            frames += got;
            if (got < k) break;
        }
    }
    if (w) { fseek(w, 0, SEEK_SET); wav_hdr(w, frames); fclose(w); }
    printf("APPAUDIO venue=%d ticks=%ld faults=%ld audio_tasks=%ld underruns=%u dropped=%u frames=%u peak=%.3f clipped=%ld last_fault=\"%s\"\n",
           venue, ticks, gcb_fault_count() - f0, gcb_audio_tasks(), gcb_audio_underruns(), gcb_audio_dropped(), frames, peak, clip, gcb_last_fault());
    fflush(stdout);
    _exit(0);
}
