/* tools/audio/rec/mixval.c — run game/audio/mixer.c on recorded MusyX
 * tasks (rsprec tasks.bin) and compare each SFD's output with the reference
 * block the emulator's RSP (HLE, comparison only) wrote for the same inputs.
 *
 *   mixval tasks.bin [interp(0 cubic|1 sinc)] [effects 0|1] [first] [count]
 * env MIX_CENTER=<bias> overrides the source-position centre offset.
 * env MIX_WAV_OURS / MIX_WAV_REF = path: write N64-rate stereo WAVs.
 * Prints per-file aggregate: SNR (dB, signal = reference), Pearson correlation,
 * worst-decile subframe correlation, and gain fit (ours vs ref).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "../../../game/audio/mixer.h"
#include "voicesel.h"
#include "../sfd_ram.h"

extern double gc_mixer_center_bias;
extern uint32_t gc_mixer_voice_mask;
extern int gc_mixer_sat_mode;
static uint8_t* g_ram;
static uint8_t vs_get(void* c, uint32_t a) { (void)c; return g_ram[a & 0x7FFFFF]; }
static void vs_put(void* c, uint32_t a, uint8_t v) { (void)c; g_ram[a & 0x7FFFFF] = v; }

static void wav_hdr(FILE* f, uint32_t frames, uint32_t rate)
{
    uint32_t data = frames * 4, v;
    uint16_t h;
    fwrite("RIFF", 1, 4, f); v = 36 + data; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); h = 1; fwrite(&h, 2, 1, f); h = 2; fwrite(&h, 2, 1, f);
    fwrite(&rate, 4, 1, f); v = rate * 4; fwrite(&v, 4, 1, f); h = 4; fwrite(&h, 2, 1, f);
    h = 16; fwrite(&h, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
}

static int cmpd(const void* a, const void* b) { double x = *(const double*)a, y = *(const double*)b; return x < y ? -1 : x > y; }

int main(int argc, char** argv)
{
    if (argc < 2) { fprintf(stderr, "usage: mixval tasks.bin [interp] [effects] [first] [count]\n"); return 2; }
    int interp = argc > 2 ? atoi(argv[2]) : 0, effects = argc > 3 ? atoi(argv[3]) : 1;
    long first = argc > 4 ? atol(argv[4]) : 0, count = argc > 5 ? atol(argv[5]) : 1L << 30;
    if (getenv("MIX_VMASK")) gc_mixer_voice_mask = (uint32_t)strtoul(getenv("MIX_VMASK"), 0, 0);
    if (getenv("MIX_SAT")) gc_mixer_sat_mode = atoi(getenv("MIX_SAT"));   /* -1 off, 0 final, 1 per voice */
    if (getenv("MIX_CENTER")) gc_mixer_center_bias = atof(getenv("MIX_CENTER"));
    FILE* f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 2; }
    g_ram = calloc(1, 0x800000);
    GcMixer m, hi;
    gc_mixer_init(&m, 0, interp);
    m.effects = effects;
    VoiceSel sel; voicesel_init(&sel);
    /* optional host-rate render of the same tasks (MIX_RATE, sinc) -> MIX_WAV_HI */
    double hrate = getenv("MIX_RATE") ? atof(getenv("MIX_RATE")) : 0;
    FILE* wh = hrate > 0 && getenv("MIX_WAV_HI") ? fopen(getenv("MIX_WAV_HI"), "wb") : NULL;
    uint32_t hframes = 0;
    if (wh) { wav_hdr(wh, 0, (uint32_t)hrate); gc_mixer_init(&hi, hrate, GC_MIX_INTERP_SINC); hi.effects = effects; }
    FILE* wo = getenv("MIX_WAV_OURS") ? fopen(getenv("MIX_WAV_OURS"), "wb") : NULL;
    FILE* wr = getenv("MIX_WAV_REF") ? fopen(getenv("MIX_WAV_REF"), "wb") : NULL;
    if (wo) wav_hdr(wo, 0, 22047);
    if (wr) wav_hdr(wr, 0, 22047);
    uint32_t wframes = 0;
    int clipst = getenv("MIX_CLIPSTAT") != NULL;
    long nover = 0, nover_fs = 0, nref_fs = 0;
    double ec = 0, ew = 0;
    double see = 0, sss = 0, sxy = 0, sxx = 0, syy = 0;
    double* corrs = malloc(sizeof(double) * 2000000);
    long ncorr = 0, ntask = 0, nsfd = 0, nsilent = 0;
    static uint8_t buf[8 << 20];
    for (;;) {
        uint32_t h[6];
        if (fread(h, 4, 6, f) != 6) break;
        if (h[0] != 0x4B53544Du) { fprintf(stderr, "bad magic\n"); return 2; }
        uint32_t outs[16], outn = 0, dptr = h[3], dsz = h[4];
        uint8_t* outb[16];
        uint32_t off = 0;
        for (uint32_t c = 0; c < h[5]; c++) {
            uint32_t ch[3];
            if (fread(ch, 4, 3, f) != 3) return 2;
            if (off + ch[1] > sizeof buf) return 2;
            if (fread(buf + off, 1, ch[1], f) != ch[1]) return 2;
            if (ch[2] == 0) memcpy(g_ram + ch[0], buf + off, ch[1]);
            else if (ch[1] == 0x300 && outn < 16) { outs[outn] = ch[0]; outb[outn++] = buf + off; }
            off += ch[1];
        }
        long tn = (long)h[1];
        for (uint32_t s2 = 0; s2 < dsz; s2++) voicesel_apply(&sel, dptr + s2 * 0xA10, vs_get, vs_put, NULL);
        if (tn < first) {
            /* keep the mixer's cross-subframe state warm */
            float tmp[2 * 8192];
            sfd_ram_render_task(&m, g_ram, dptr, dsz, tmp, 8192);
            if (wh) sfd_ram_render_task(&hi, g_ram, dptr, dsz, tmp, 8192);
            continue;
        }
        if (tn >= first + count) break;
        ntask++;
        if (wh) {
            float ho[2 * 8192];
            int hn = sfd_ram_render_task(&hi, g_ram, dptr, dsz, ho, 8192);
            for (int i = 0; i < 2 * hn; i++) {
                double y = ho[i] * 32768.0;
                int16_t q = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : lrint(y));
                fwrite(&q, 2, 1, wh);
            }
            hframes += (uint32_t)hn;
        }
        for (uint32_t s = 0; s < dsz && s < outn; s++) {
            float o[2 * 512];
            int n = sfd_ram_render_sfd(&m, g_ram, dptr + s * 0xA10, o, 512);
            if (n != 192) { fprintf(stderr, "n=%d\n", n); return 2; }
            const uint8_t* rb = outb[s];
            double lxy = 0, lxx = 0, lyy = 0;
            for (int i = 0; i < 384; i++) {
                double ref = (int16_t)(rb[2 * i] << 8 | rb[2 * i + 1]);
                double ours = o[i] * 32768.0;
                if (clipst) {   /* MIX_CLIPSTAT: what the reference holds where the float mix leaves s16 */
                    if (fabs(ref) >= 32767) nref_fs++;
                    if (ours > 32767 || ours < -32768) {
                        nover++;
                        if (fabs(ref) >= 32767) nover_fs++;
                        double c = ours > 32767 ? 32767 : -32768;
                        double wv = (double)(int16_t)(int32_t)lrint(ours);
                        ec += (c - ref) * (c - ref); ew += (wv - ref) * (wv - ref);
                        if (nover <= 20) printf("over: task %ld sfd %u i %d ours %.0f ref %.0f\n", tn, s, i, ours, ref);
                    }
                }
                if (ours > 32767) ours = 32767;
                if (ours < -32768) ours = -32768;
                see += (ours - ref) * (ours - ref); sss += ref * ref;
                sxy += ours * ref; sxx += ours * ours; syy += ref * ref;
                lxy += ours * ref; lxx += ours * ours; lyy += ref * ref;
                if (wo) { int16_t q = (int16_t)lrint(ours); fwrite(&q, 2, 1, wo); }
                if (wr) { int16_t q = (int16_t)ref; fwrite(&q, 2, 1, wr); }
            }
            wframes += 192;
            nsfd++;
            if (lyy > 384.0 * 100 * 100) corrs[ncorr++] = lxy / sqrt(lxx * lyy + 1e-9);
            else nsilent++;
            if (getenv("MIX_DEBUG") && lyy > 384.0 * 100 * 100 && lxy / sqrt(lxx * lyy + 1e-9) < atof(getenv("MIX_DEBUG")))
                printf("bad task %ld sfd %u corr %.3f rms ref %.0f ours %.0f\n", tn, s, lxy / sqrt(lxx * lyy + 1e-9), sqrt(lyy / 384), sqrt(lxx / 384));
        }
    }
    if (wh) { fseek(wh, 0, SEEK_SET); wav_hdr(wh, hframes, (uint32_t)hrate); fclose(wh); }
    if (wo) { fseek(wo, 0, SEEK_SET); wav_hdr(wo, wframes, 22047); fclose(wo); }
    if (wr) { fseek(wr, 0, SEEK_SET); wav_hdr(wr, wframes, 22047); fclose(wr); }
    if (clipst)
        printf("CLIPSTAT samples over s16 in the float mix: %ld; of them reference at full scale: %ld; reference full-scale samples overall: %ld; "
               "rms error there: clamp %.0f, s16 wrap %.0f\n", nover, nover_fs, nref_fs,
               nover ? sqrt(ec / nover) : 0.0, nover ? sqrt(ew / nover) : 0.0);
    qsort(corrs, ncorr, sizeof(double), cmpd);
    printf("tasks %ld sfd %ld (quiet %ld)  SNR %.2f dB  corr %.5f  gain %.4f  subframe corr p10 %.4f median %.4f min %.4f\n",
           ntask, nsfd, nsilent, 10 * log10(sss / (see + 1e-9)), sxy / sqrt(sxx * syy + 1e-9), sxy / (sxx + 1e-9),
           ncorr ? corrs[ncorr / 10] : 0, ncorr ? corrs[ncorr / 2] : 0, ncorr ? corrs[0] : 0);
    return 0;
}
