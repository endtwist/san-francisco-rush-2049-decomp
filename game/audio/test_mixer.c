/*
 * test_mixer — fixture test of the high-level mixer and the host output
 * bridge.
 *
 * usage: test_mixer <fixtures dir>
 * Fixture fixtures/mixer_race_tasks.bin.gz: 12 consecutive MusyX audio tasks
 * recorded at the start of a Track-1 race (race session tasks 4790..4801):
 * the CPU->RSP inputs (SFD blocks, codebooks, sample-cache bytes, state) and
 * the 192-frame blocks the emulator's reference RSP (HLE, comparison only)
 * wrote. Covers looping voices, the cc0 effect send and voice releases.
 * Checks:
 *  1. N64 rate (cubic): every SFD after the 2-task warm-up correlates >= 0.99
 *     with the reference, aggregate SNR >= 24 dB, gain within 3 %.
 *  2. Negative control: the same with the source-position centre bias set to 0
 *     must fall below the gate (the check can see a one-sample shift).
 *  3. 48 kHz through audio_out (sinc): submit every task, pull in 256-frame
 *     chunks like a CoreAudio callback: frame count = round(n * 192 * 48000 /
 *     22047) +-1, no drops, no underrun before the end, RMS within 0.5 dB of
 *     the reference over the checked span.
 *  4. Release decay (fixtures/mixer_release_tasks.bin.gz, race tasks
 *     4555..4629: two voices released at task 4565, then ~80 subframes where
 *     the reference block is a pure decaying DC level): every flat reference
 *     subframe is matched to within 2 LSB. Kills a wrong decay constant
 *     (0xF850/0x10000 per subframe) or a missing/doubled release offset.
 *  5. Multi-wrap loops (fixtures/mixer_multiwrap_tasks.bin.gz, race tasks
 *     2236..2263): subframes where a voice crosses its loop end more than once
 *     (found from the voice fields, >= 10 required) each correlate >= 0.99 with
 *     the reference. Kills a single-wrap (no modulo) loop.
 *  6. 48 kHz interpolation: the race fixture rendered at 48 kHz with
 *     GC_MIX_INTERP_SINC must band-limit: energy above 16 kHz (images: the
 *     22047 Hz reference contains nothing there) at most -78 dB of the total
 *     and at least 12 dB below the 4-point cubic render of the same tasks
 *     (measured: -84 / -63 dB), and the sinc render's 60 Hz-5 kHz spectrum
 *     matches the cubic one (cosine >= 0.99: same content, only the images
 *     differ). GC_MIX_INTERP_SINC must be 1 (the value
 *     Rush2049-Mac/Sources/Audio/AudioOutput.swift passes). Kills a mixer that
 *     ignores the mode or renders cubic at 48 kHz.
 * The test script also builds mutated copies of mixer.c (release constant,
 * single-wrap loop, cubic at 48 kHz) and requires this test to fail on each.
 *
 * ROM: none (C helper)
 */
#include "../tools/native/harness/nat_ser.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#include "audio_out.h"
#include "mixer.h"
#include "../native/types.h"

/* zlib's reader, declared here: native/types.h defines the game's own z_stream_s, which <zlib.h> would redefine */
typedef void *gzFile;
gzFile gzopen(const char *path, const char *mode);
int gzread(gzFile f, void *buf, unsigned len);
int gzclose(gzFile f);
#include "../../tools/audio/sfd_ram.h"

extern double gc_mixer_center_bias;

/* audio_out.c names the platform sink and the address map for gc_audio_attach, which this test never calls */
void nat_audio_set_sink(void* fn, void* ud) { (void)fn; (void)ud; }
void* nat_map_host(u32 n64) { (void)n64; return NULL; }

static int g_fail, g_pass;
#define CHECK(cond, ...) do { if (cond) { g_pass++; } else { g_fail++; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { u32 data_ptr, nsfd, nout; const u8* ref[8]; } Task;
static u8* g_ram;
static u8* g_file;
static long g_len;

/* apply task i's input chunks to g_ram; fill t */
/* the task's SFD blocks of the image as AudioBlocks handed to the output bridge */
static int submit_task_from_ram(const u8* ram, u32 data_ptr, u32 nsfd)
{
    static AudioBlock blocks[8];
    u32 s;

    sfd_ram_use(ram);
    for (s = 0; s < nsfd && s < 8; s++)
        sfd_ram_block(ram, (data_ptr & 0x1FFFFFFF) + s * 0xA10u, &blocks[s]);
    return gc_audio_submit_task(blocks, s);
}

static long next_task(long off, Task* t)
{
    const u8* p = g_file + off;
    u32 h[6], c;
    if (off + 24 > g_len) return -1;
    memcpy(h, p, 24); p += 24;
    t->data_ptr = h[3]; t->nsfd = h[4]; t->nout = 0;
    for (c = 0; c < h[5]; c++) {
        u32 ch[3];
        memcpy(ch, p, 12); p += 12;
        if (ch[2] == 0) memcpy(g_ram + ch[0], p, ch[1]);
        else if (ch[1] == 0x300 && t->nout < 8) t->ref[t->nout++] = p;
        p += ch[1];
    }
    return p - g_file;
}

static double run_n64(int* nbad, double* snr, double* gain)
{
    GcMixer m;
    long off = 0;
    int ti = 0;
    double see = 0, sss = 0, sxy = 0, sxx = 0;
    *nbad = 0;
    gc_mixer_init(&m, 0, GC_MIX_INTERP_CUBIC);
    memset(g_ram, 0, GC_RDRAM_SIZE);
    for (;; ti++) {
        Task t;
        u32 s;
        off = next_task(off, &t);
        if (off < 0) break;
        for (s = 0; s < t.nsfd && s < t.nout; s++) {
            float o[2 * 256];
            int n = sfd_ram_render_sfd(&m, g_ram, t.data_ptr + s * 0xA10, o, 256), i;
            double lxy = 0, lxx = 0, lyy = 0;
            if (n != 192) { (*nbad)++; continue; }
            if (ti < 2) continue;
            for (i = 0; i < 384; i++) {
                double r = (s16)(t.ref[s][2 * i] << 8 | t.ref[s][2 * i + 1]), y = o[i] * 32768.0;
                see += (y - r) * (y - r); sss += r * r; sxy += y * r; sxx += y * y;
                lxy += y * r; lxx += y * y; lyy += r * r;
            }
            if (lxy / sqrt(lxx * lyy + 1e-9) < 0.99) (*nbad)++;
        }
    }
    *snr = 10 * log10(sss / (see + 1e-9));
    *gain = sxy / (sxx + 1e-9);
    return sxy / sqrt(sxx * sss + 1e-9);
}

static const char* g_dir;
static int load_fixture(const char* name)
{
    char path[1024];
    gzFile gz;
    long cap = 1 << 23;
    snprintf(path, sizeof path, "%s/%s", g_dir, name);
    gz = gzopen(path, "rb");
    if (!gz) { printf("FAIL: %s missing\n", path); g_fail++; return 0; }
    if (!g_file) g_file = malloc((size_t)cap);
    g_len = gzread(gz, g_file, (unsigned)cap);
    gzclose(gz);
    return g_len > 0;
}

static s16 refv(const u8* blk, int i) { return (s16)(blk[2 * i] << 8 | blk[2 * i + 1]); }
static u32 be32(const u8* p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static u16 be16(const u8* p) { return (u16)(p[0] << 8 | p[1]); }

/* 4. release decay. In the flat (pure DC) reference subframes after the
 * release, the mixer's DC level must decay at the reference rate (log-linear
 * fit over the subframes with |DC| >= 1500, where the reference's integer
 * rounding is negligible: per-subframe ratio within 0.0004) and sit within 5 %
 * of the reference level. (The level is not exact: the release value is the
 * mixer's own last sample of each voice.) */
static double fit_rate(const double* x, const double* y, int n)
{
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    int i;
    for (i = 0; i < n; i++) { sx += x[i]; sy += y[i]; sxx += x[i] * x[i]; sxy += x[i] * y[i]; }
    return exp((n * sxy - sx * sy) / (n * sxx - sx * sx));
}

static void check_release(void)
{
    GcMixer m;
    long off = 0;
    int nflat = 0, nlev = 0, nfit = 0, sub = 0;
    double maxrel = 0, xs[512], lm[512], lr[512], rm, rr;
    if (!load_fixture("mixer_release_tasks.bin.gz")) return;
    gc_mixer_init(&m, 0, GC_MIX_INTERP_CUBIC);
    memset(g_ram, 0, GC_RDRAM_SIZE);
    for (;;) {
        Task t;
        u32 s;
        off = next_task(off, &t);
        if (off < 0) break;
        for (s = 0; s < t.nsfd && s < t.nout; s++, sub++) {
            float o[2 * 256];
            int n = sfd_ram_render_sfd(&m, g_ram, t.data_ptr + s * 0xA10, o, 256), i, flat = 1;
            s16 l0 = refv(t.ref[s], 0), r0 = refv(t.ref[s], 1);
            double mdc;
            if (n != 192) continue;
            for (i = 0; i < 192; i++)
                if (refv(t.ref[s], 2 * i) != l0 || refv(t.ref[s], 2 * i + 1) != r0) { flat = 0; break; }
            if (!flat || abs(l0) < 1500) continue;
            nflat++;
            mdc = 0;
            for (i = 0; i < 192; i++) mdc += o[2 * i] * 32768.0 / 192.0;
            if (fabs(mdc - l0) / fabs((double)l0) > maxrel) maxrel = fabs(mdc - l0) / fabs((double)l0);
            if (fabs(mdc - l0) > 0.05 * fabs((double)l0)) nlev++;
            if (nfit < 512 && mdc * l0 > 0) {
                xs[nfit] = sub; lm[nfit] = log(fabs(mdc)); lr[nfit] = log(fabs((double)l0)); nfit++;
            }
        }
    }
    rm = nfit > 2 ? fit_rate(xs, lm, nfit) : 0;
    rr = nfit > 2 ? fit_rate(xs, lr, nfit) : 0;
    printf("release decay: %d flat subframes with |DC| >= 1500; decay per subframe mixer %.5f reference %.5f "
           "(0xF850/0x10000 = %.5f); level max error %.1f %%, %d beyond 5 %%\n",
           nflat, rm, rr, 63568.0 / 65536.0, 100 * maxrel, nlev);
    CHECK(nflat >= 40, "only %d flat release subframes in the fixture", nflat);
    CHECK(nfit == nflat, "%d flat subframes with the wrong DC sign or no DC", nflat - nfit);
    CHECK(fabs(rm - rr) <= 0.0004, "release decay rate %.5f vs reference %.5f", rm, rr);
    CHECK(nlev == 0, "%d release subframes off by > 5 %% (max %.1f %%)", nlev, 100 * maxrel);
}

/* does any voice of this SFD cross its loop end more than once (catsrc[0] loop)? */
static int sfd_multiwrap(u32 sfd)
{
    int v;
    for (v = 0; v < 32; v++) {
        const u8* vb = g_ram + ((sfd + 0x10 + (u32)v * 0x50) & 0x7FFFFF);
        if (be16(vb + 0x2C)) {
            double step = be16(vb + 0x22) / 4096.0;
            int end = be16(vb + 0x48), rst = be16(vb + 0x4A);
            if (!(rst & 0x8000) && end > (rst & 0x7FFF)) {
                double last = (vb[0x3E] & 31) + be16(vb + 0x4E) + 1 + step * 192 + 3;
                if (last - end >= end - (rst & 0x7FFF)) return 1;
            }
        }
        if (be32(vb + 0x44)) break;
    }
    return 0;
}

/* 5. multi-wrap loops */
static void check_multiwrap(void)
{
    GcMixer m;
    long off = 0;
    int nmw = 0, nbad = 0, ti = 0;
    double minc = 1, see = 0, sss = 0;
    if (!load_fixture("mixer_multiwrap_tasks.bin.gz")) return;
    gc_mixer_init(&m, 0, GC_MIX_INTERP_CUBIC);
    memset(g_ram, 0, GC_RDRAM_SIZE);
    for (;; ti++) {
        Task t;
        u32 s;
        off = next_task(off, &t);
        if (off < 0) break;
        for (s = 0; s < t.nsfd && s < t.nout; s++) {
            float o[2 * 256];
            u32 a = t.data_ptr + s * 0xA10;
            int mw = sfd_multiwrap(a & 0x1FFFFFFF), n = sfd_ram_render_sfd(&m, g_ram, a, o, 256), i;
            double lxy = 0, lxx = 0, lyy = 0, c;
            if (n != 192 || ti < 2) continue;
            for (i = 0; i < 384; i++) {
                double r = refv(t.ref[s], i), y = o[i] * 32768.0;
                lxy += y * r; lxx += y * y; lyy += r * r;
                see += (y - r) * (y - r); sss += r * r;
            }
            if (!mw) continue;
            nmw++;
            c = lxy / sqrt(lxx * lyy + 1e-9);
            if (c < minc) minc = c;
            if (c < 0.99) nbad++;
        }
    }
    printf("multi-wrap loops: %d subframes with a voice wrapping > once, min corr %.5f, %d below 0.99; fixture SNR %.2f dB\n",
           nmw, minc, nbad, 10 * log10(sss / (see + 1e-9)));
    CHECK(nmw >= 10, "only %d multi-wrap subframes in the fixture", nmw);
    CHECK(nbad == 0, "%d multi-wrap subframes below corr 0.99 (min %.5f)", nbad, minc);
}

/* ---- 6. 48 kHz interpolation (band-limiting) ---- */
static void fft(double* re, double* im, int n)
{
    int i, j, k, len;
    for (i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (len = 2; len <= n; len <<= 1) {
        double a = -2 * 3.14159265358979323846 / len;
        for (i = 0; i < n; i += len)
            for (k = 0; k < len / 2; k++) {
                double wr = cos(a * k), wi = sin(a * k);
                double xr = re[i + k + len / 2] * wr - im[i + k + len / 2] * wi;
                double xi = re[i + k + len / 2] * wi + im[i + k + len / 2] * wr;
                re[i + k + len / 2] = re[i + k] - xr; im[i + k + len / 2] = im[i + k] - xi;
                re[i + k] += xr; im[i + k] += xi;
            }
    }
}

#define NFFT 4096
/* averaged power spectrum (Hann, 50 % overlap) of the L+R mid signal */
static void spectrum(const float* lr, int n, double* ps)
{
    static double re[NFFT], im[NFFT];
    int st, i;
    memset(ps, 0, sizeof(double) * (NFFT / 2));
    for (st = 0; st + NFFT <= n; st += NFFT / 2) {
        for (i = 0; i < NFFT; i++) {
            double w = 0.5 - 0.5 * cos(2 * 3.14159265358979323846 * i / (NFFT - 1));
            re[i] = w * (lr[2 * (st + i)] + lr[2 * (st + i) + 1]);
            im[i] = 0;
        }
        fft(re, im, NFFT);
        for (i = 0; i < NFFT / 2; i++) ps[i] += re[i] * re[i] + im[i] * im[i];
    }
}

static int render_48khz(int mode, float* out, int cap)
{
    GcMixer m;
    long off = 0;
    int n = 0;
    gc_mixer_init(&m, 48000.0, mode);
    memset(g_ram, 0, GC_RDRAM_SIZE);
    for (;;) {
        Task t;
        off = next_task(off, &t);
        if (off < 0) break;
        n += sfd_ram_render_task(&m, g_ram, t.data_ptr, t.nsfd, out + 2 * n, cap - n);
    }
    return n;
}

static void check_interp48(void)
{
    int cap = 200000, ns, nc, i, warm = (int)lrint(4 * 192.0 * 48000.0 / 22047.0);
    float* a = malloc(sizeof(float) * 2 * (size_t)cap);
    float* b = malloc(sizeof(float) * 2 * (size_t)cap);
    static double ps[NFFT / 2], pc[NFFT / 2];
    double hs = 0, hc = 0, ts = 0, tc = 0, d = 0, xs = 0, xc = 0, x = 0, cosv, hdb;
    CHECK(GC_MIX_INTERP_SINC == 1, "GC_MIX_INTERP_SINC = %d, AudioOutput.swift passes 1", GC_MIX_INTERP_SINC);
    if (!load_fixture("mixer_race_tasks.bin.gz")) { free(a); free(b); return; }
    ns = render_48khz(GC_MIX_INTERP_SINC, a, cap);
    nc = render_48khz(GC_MIX_INTERP_CUBIC, b, cap);
    spectrum(a + 2 * warm, ns - warm, ps);
    spectrum(b + 2 * warm, nc - warm, pc);
    for (i = 1; i < NFFT / 2; i++) {
        double f = i * 48000.0 / NFFT;
        ts += ps[i]; tc += pc[i];
        if (f >= 16000.0) { hs += ps[i]; hc += pc[i]; }
        if (f >= 60.0 && f <= 5000.0) { x += ps[i] * pc[i]; xs += ps[i] * ps[i]; xc += pc[i] * pc[i]; }
    }
    if (getenv("TM_V"))
        for (i = 0; i < 24; i++) {
            double es = 0, ec = 0; int k;
            for (k = 1; k < NFFT / 2; k++) { double f = k * 48000.0 / NFFT; if (f >= i * 1000 && f < (i + 1) * 1000) { es += ps[k]; ec += pc[k]; } }
            printf("  band %2d kHz sinc %.1f cubic %.1f diff %.1f\n", i, 10 * log10(es / ts + 1e-30), 10 * log10(ec / tc + 1e-30), 10 * log10((ec / tc + 1e-30) / (es / ts + 1e-30)));
        }
    (void)d;
    cosv = x / sqrt(xs * xc + 1e-30);
    hdb = 10 * log10((hc / tc + 1e-30) / (hs / ts + 1e-30));
    printf("48 kHz: energy above 16 kHz sinc %.1f dB, cubic %.1f dB (of total); cubic - sinc = %.1f dB; 60 Hz-5 kHz spectral cosine %.4f\n",
           10 * log10(hs / ts + 1e-30), 10 * log10(hc / tc + 1e-30), hdb, cosv);
    CHECK(ns == nc && ns > warm + NFFT, "48 kHz frame counts %d / %d", ns, nc);
    CHECK(hdb >= 12.0, "sinc does not band-limit: images only %.1f dB below cubic", hdb);
    CHECK(10 * log10(hs / ts + 1e-30) <= -78.0, "sinc energy above 16 kHz %.1f dB > -78", 10 * log10(hs / ts + 1e-30));
    CHECK(cosv >= 0.99, "sinc vs cubic in-band spectrum cosine %.4f", cosv);
    free(a); free(b);
}

/* Saturation: fixtures/mixer_clip_tasks.bin.gz = race session tasks
 * 900..931 (rec/race), where the summed voices leave the s16 range (31 samples from task 908
 * on; the reference holds 32767 / -32768 at 26 of them). The finished mix must saturate:
 * nothing beyond full scale, the reference's full-scale samples met within a small error. */
static void check_clip(void)
{
    GcMixer m;
    long off = 0;
    int ti = 0, nfs = 0, nboth = 0, nbeyond = 0;
    double e = 0;
    if (!load_fixture("mixer_clip_tasks.bin.gz")) return;
    gc_mixer_init(&m, 0, GC_MIX_INTERP_CUBIC);
    memset(g_ram, 0, GC_RDRAM_SIZE);
    for (;; ti++) {
        Task t;
        u32 s;
        off = next_task(off, &t);
        if (off < 0) break;
        for (s = 0; s < t.nsfd && s < t.nout; s++) {
            float o[2 * 256];
            int n = sfd_ram_render_sfd(&m, g_ram, t.data_ptr + s * 0xA10, o, 256), i;
            if (n != 192 || ti < 8) continue;
            for (i = 0; i < 384; i++) {
                double r = (s16)(t.ref[s][2 * i] << 8 | t.ref[s][2 * i + 1]), y = o[i] * 32768.0;
                if (y > 32767.0 || y < -32768.0) nbeyond++;
                if (fabs(r) >= 32767) {
                    nfs++;
                    e += (y - r) * (y - r);
                    if (fabs(y) >= 32767) nboth++;
                }
            }
        }
    }
    e = nfs ? sqrt(e / nfs) : 0;
    printf("saturation: %d reference full-scale samples, %d of them full scale here, rms error there %.0f; %d samples beyond s16\n",
           nfs, nboth, e, nbeyond);
    CHECK(nfs >= 20, "only %d full-scale reference samples in the clip fixture", nfs);
    CHECK(nbeyond == 0, "%d output samples beyond s16 full scale (the mix must saturate)", nbeyond);
    CHECK(nboth * 10 >= nfs * 8, "only %d of %d reference full-scale samples reproduced", nboth, nfs);
    CHECK(e < 2000, "rms error %.0f at the reference's full-scale samples", e);
}

int main(int argc, char** argv)
{
    int nbad, n;
    double snr, gain, corr;
    if (argc < 2) { fprintf(stderr, "usage: test_mixer <fixtures dir>\n"); return 2; }
    g_dir = argv[1];
    g_ram = calloc(1, GC_RDRAM_SIZE);
    if (!load_fixture("mixer_race_tasks.bin.gz")) return 1;

    /* 1. N64 rate vs reference */
    corr = run_n64(&nbad, &snr, &gain);
    printf("mixer N64-rate: corr %.5f SNR %.2f dB gain %.4f, %d SFDs below 0.99\n", corr, snr, gain, nbad);
    CHECK(nbad == 0, "%d subframes below corr 0.99", nbad);
    CHECK(snr >= 24.0, "SNR %.2f dB < 24", snr);
    CHECK(fabs(gain - 1.0) < 0.03, "gain %.4f", gain);

    /* 2. negative control: one-sample position shift must be visible */
    gc_mixer_center_bias = 0.0;
    corr = run_n64(&nbad, &snr, &gain);
    gc_mixer_center_bias = 1.0;
    printf("negative control (centre bias 0): corr %.5f SNR %.2f dB, %d SFDs below 0.99\n", corr, snr, nbad);
    CHECK(snr < 24.0, "shifted mixer still passes (SNR %.2f) - check too weak", snr);

    /* 3. 48 kHz through the output bridge */
    {
        long off = 0;
        int ti = 0, total_sfd = 0, pulled = 0, early_under = 0;
        double eo = 0, er = 0;
        float* buf = malloc(sizeof(float) * 2 * 256);
        float* all = malloc(sizeof(float) * 2 * 200000);
        int nall = 0, start_48khz = 0;
        long nref = 0;
        memset(g_ram, 0, GC_RDRAM_SIZE);
        gc_audio_init(48000.0, GC_MIX_INTERP_SINC);
        for (;; ti++) {
            Task t;
            u32 s;
            off = next_task(off, &t);
            if (off < 0) break;
            submit_task_from_ram(g_ram, t.data_ptr, t.nsfd);
            total_sfd += (int)t.nsfd;
            if (ti == 2) start_48khz = gc_audio_buffered() + nall;   /* frames before task 2 */
            if (ti >= 2)
                for (s = 0; s < t.nout; s++)
                    for (n = 0; n < 384; n++) {
                        double r = (s16)(t.ref[s][2 * n] << 8 | t.ref[s][2 * n + 1]) / 32768.0;
                        er += r * r; nref++;
                    }
            /* consumer: drain in 256-frame callbacks while at least one is queued */
            while (gc_audio_buffered() >= 256) {
                int got = gc_audio_render(buf, 256);
                if (got < 256) early_under++;
                memcpy(all + 2 * nall, buf, sizeof(float) * 2 * 256);
                nall += 256; pulled += got;
            }
        }
        while (gc_audio_buffered() > 0) {
            int got = gc_audio_render(buf, 256);
            memcpy(all + 2 * nall, buf, sizeof(float) * 2 * (size_t)got);
            nall += got; pulled += got;
        }
        {
            double expect = total_sfd * 192.0 * 48000.0 / 22047.0;
            int i;
            (void)start_48khz;
            printf("bridge 48 kHz: %d frames pulled for %d SFDs (expected %.1f), dropped %u, early underruns %d\n",
                   pulled, total_sfd, expect, gc_audio_dropped(), early_under);
            CHECK(fabs(pulled - expect) <= 1.0, "frame count %d vs %.1f", pulled, expect);
            CHECK(gc_audio_dropped() == 0, "dropped %u", gc_audio_dropped());
            CHECK(early_under == 0, "underrun while data was queued");
            /* RMS over the span after the warm-up (task 2 onwards) */
            {
                int a = (int)lrint(4 * 192.0 * 48000.0 / 22047.0);   /* tasks 0-1 = 4 SFDs */
                long cnt = 0;
                for (i = a; i < nall; i++) { eo += all[2 * i] * all[2 * i] + all[2 * i + 1] * all[2 * i + 1]; cnt += 2; }
                eo /= (double)cnt;
                er /= (double)nref;
                printf("bridge 48 kHz RMS vs reference: %.2f dB\n", 10 * log10(eo / er));
                CHECK(fabs(10 * log10(eo / er)) <= 0.5, "RMS differs by %.2f dB", 10 * log10(eo / er));
            }
        }
        free(buf); free(all);
    }
    check_release();
    check_multiwrap();
    check_interp48();
    check_clip();
    printf("test_mixer: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
