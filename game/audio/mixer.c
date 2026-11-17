/*
 * mixer — high-level MusyX v1 mixer: synthesises one audio task on the host.
 *
 * Replaces the RSP audio microcode stage (see mixer.h). It decodes the ADPCM
 * sample bytes each voice points at, resamples them at the voice pitch, applies
 * the four per-voice envelope ramps and mixes to float stereo.
 *
 * Voice contract (what the CPU engine writes per voice, 0x50 bytes, BE):
 *   +0x00 u32 env[4]      Q16.16 gains for {left, right, send cc0, send e50}
 *                         (gain = (env >> 16) / 32768)
 *   +0x10 s32 env_step[4] added per DAC frame
 *   +0x20 u16 pitch_frac  Q0.16 start phase; +0x22 u16 pitch_step Q4.12 source
 *                         samples per DAC frame
 *   +0x24 catsrc[2]       {u32 p1, u32 p2, u16 n1, u16 n2}: ADPCM block bytes =
 *                         p1[0..n1) ++ p2[0..n2) (sample-cache lines); [0] is the
 *                         current position, [1] the loop-start blocks
 *   +0x3C u8 frames[2]    32-sample frames to decode from catsrc[0] / [1]
 *   +0x3E u8 skip[2]      skip >= 32: first block's A frame is skipped; the low
 *                         5 bits are the start offset inside the first frame
 *   +0x40 u32 codebook    0x100-byte codebook (engine's codebook cache)
 *   +0x44 u32 out         non-zero on the last voice: output buffer (ends list)
 *   +0x48 u16 end, +0x4A u16 restart (bit 15: index into the catsrc[1] frames,
 *         else into catsrc[0]'s), +0x4E u16 start bias
 * Positions are counted in decoded samples from the first decoded frame of
 * catsrc[0]. These fields are the CPU->RSP data contract, not code from any
 * RSP implementation.
 *
 * ROM: none (C helper)
 */
#include "mixer.h"
#include "musyx_adpcm.h"
#include <math.h>
#include <string.h>

#define MAXFR   255
#define BUFS    (MAXFR * 32 + 64)
#define HIST    64

/* ---- RDRAM (big-endian) ---- */
static u32 rd32(const u8* r, u32 a)
{
    a &= 0x7FFFFF;
    if (a > GC_RDRAM_SIZE - 4) return 0;
    return (u32)r[a] << 24 | (u32)r[a + 1] << 16 | (u32)r[a + 2] << 8 | r[a + 3];
}
static u16 rd16(const u8* r, u32 a)
{
    a &= 0x7FFFFF;
    if (a > GC_RDRAM_SIZE - 2) return 0;
    return (u16)(r[a] << 8 | r[a + 1]);
}

/* ---- windowed-sinc table: sinc(x) * kaiser(x / ZC), x in [0, ZC] ---- */
#define GC_PI   3.14159265358979323846
#define ZC      8
#define TRES    1024
static float g_sinc[ZC * TRES + 2];
static int g_sinc_ready;

static double bessel_i0(double x)
{
    double s = 1, t = 1;
    int k;
    for (k = 1; k < 40; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
    return s;
}
static void sinc_init(void)
{
    const double beta = 8.0, ib = 1.0 / bessel_i0(beta);
    int i;
    if (g_sinc_ready) return;
    for (i = 0; i <= ZC * TRES + 1; i++) {
        double x = (double)i / TRES, w, s;
        double r = x / ZC;
        w = r >= 1.0 ? 0.0 : bessel_i0(beta * sqrt(1.0 - r * r)) * ib;
        s = x == 0 ? 1.0 : sin(GC_PI * x) / (GC_PI * x);
        g_sinc[i] = (float)(s * w);
    }
    g_sinc_ready = 1;
}
static float sinc_at(double x)
{
    double ax = fabs(x) * TRES;
    int i;
    double f;
    if (ax >= ZC * TRES) return 0.0f;
    i = (int)ax;
    f = ax - i;
    return (float)(g_sinc[i] + (g_sinc[i + 1] - g_sinc[i]) * f);
}

/* ---- one voice's decoded source ---- */
typedef struct {
    s16 a[BUFS];      /* catsrc[0] frames */
    s16 b[BUFS];      /* catsrc[1] frames */
    int na, nb;
    int end, restart, restart_in_b;
    s16 hist[HIST];   /* samples before index 0 (from the previous subframe) */
    int nhist;
} Src;


/* diagnostics: centre offset of the source position (see pos0) */
double gc_mixer_center_bias = 1.0;
u32 gc_mixer_voice_mask = 0xFFFFFFFFu;  /* diagnostics: voices to mix */
/* diagnostics: 0 = saturate the finished mix to s16 (the model), 1 = also
 * saturate after every voice's accumulation, -1 = off */
int gc_mixer_sat_mode = 0;

static void gather(const u8* r, u32 cs, u8* dst, int cap, int* len)
{
    u32 p1 = rd32(r, cs) & 0x1FFFFFFF, p2 = rd32(r, cs + 4) & 0x1FFFFFFF;
    int n1 = rd16(r, cs + 8), n2 = rd16(r, cs + 10), n = 0, i;
    for (i = 0; i < n1 && n < cap; i++) dst[n++] = r[(p1 + i) & 0x7FFFFF];
    for (i = 0; i < n2 && n < cap; i++) dst[n++] = r[(p2 + i) & 0x7FFFFF];
    *len = n;
}

/* decode `frames` 32-sample frames from ADPCM block bytes, starting with the
 * B frame of the first block when skip >= 32 */
static int decode_frames(const u8* bytes, int len, const s16 book[128], int frames, int skip, s16* out)
{
    int f, n = 0, sub = skip >= 32 ? 1 : 0, blk = 0;
    for (f = 0; f < frames; f++) {
        const u8* b = bytes + blk * 40;
        if (blk * 40 + 40 > len) break;
        if (sub == 0) musyx_decode_frame(b + 0, b + 8, book, out + n);
        else          musyx_decode_frame(b + 4, b + 24, book, out + n);
        n += 32;
        if (++sub == 2) { sub = 0; blk++; }
    }
    return n;
}

static int decode_pcm(const u8* bytes, int len, s16* out, int cap)
{
    int i, n = len / 2;
    if (n > cap) n = cap;
    for (i = 0; i < n; i++) out[i] = (s16)(bytes[2 * i] << 8 | bytes[2 * i + 1]);
    return n;
}

/* sample at integer index k of the voice's traversal space */
static float fetch(const Src* s, long k)
{
    if (k >= s->end) {
        long j = s->restart + (k - s->end);
        if (s->restart_in_b) return j >= 0 && j < s->nb ? s->b[j] : 0.0f;
        /* loop inside the catsrc[0] frames: may wrap more than once per subframe */
        if (s->end > s->restart) j = s->restart + (k - s->end) % (s->end - s->restart);
        k = j;
        if (k >= s->end) return 0.0f;
    }
    if (k < 0) {
        long h = s->nhist + k;
        if (h >= 0 && h < s->nhist) return s->hist[h];
        return s->na ? s->a[0] : 0.0f;
    }
    return k < s->na ? s->a[k] : (s->na ? s->a[s->na - 1] : 0.0f);
}

static float interp(const Src* s, double pos, int mode, double fc)
{
    long k = (long)floor(pos);
    double f = pos - (double)k;
    if (mode == GC_MIX_INTERP_CUBIC) {
        float y0 = fetch(s, k - 1), y1 = fetch(s, k), y2 = fetch(s, k + 1), y3 = fetch(s, k + 2);
        double c1 = 0.5 * (y2 - y0);
        double c2 = y0 - 2.5 * y1 + 2.0 * y2 - 0.5 * y3;
        double c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
        return (float)(((c3 * f + c2) * f + c1) * f + y1);
    } else {
        int half = (int)ceil(ZC / fc), t;
        double acc = 0, wsum = 0;
        if (half > 32) half = 32;
        for (t = -half + 1; t <= half; t++) {
            double w = sinc_at(((double)t - f) * fc);
            acc += w * fetch(s, k + t);
            wsum += w;
        }
        return (float)(wsum != 0 ? acc / wsum : 0);
    }
}

void gc_mixer_init(GcMixer* m, double out_rate, int interp_mode)
{
    memset(m, 0, sizeof *m);
    m->out_rate = out_rate;
    m->interp = interp_mode;
    m->gain = 1.0f;
    m->effects = 1;
    sinc_init();
}

/* Recover history for a voice: find the previous subframe's traversal tail
 * whose samples line up with this subframe's first decoded frame. */
static void attach_history(Src* s, const s16* tail, int ntail)
{
    int d, i, best = -1;
    s->nhist = 0;
    if (ntail < 32 || s->na < 32) return;
    for (d = ntail - 32; d >= 0; d--) {
        for (i = 0; i < 32; i++) if (tail[d + i] != s->a[i]) break;
        if (i == 32) { best = d; break; }
    }
    if (best <= 0) return;
    s->nhist = best < HIST ? best : HIST;
    memcpy(s->hist, tail + best - s->nhist, (size_t)s->nhist * sizeof(s16));
}

static void save_tail(const Src* s, s16* tail, int* ntail, double pos_last)
{
    long k1 = (long)floor(pos_last) + ZC + 2, k0 = k1 - 512, k;
    int n = 0;
    if (k0 < -s->nhist) k0 = -s->nhist;
    for (k = k0; k < k1 && n < 512; k++) tail[n++] = (s16)fetch(s, k);
    *ntail = n;
}

static Src g_src;   /* scratch; the mixer is not re-entrant */

int gc_mixer_render_sfd(GcMixer* m, const u8* r, u32 sfd, float* out, int cap)
{
    double ratio = m->out_rate > 0 ? GC_MIXER_N64_RATE / m->out_rate : 1.0;
    double tau0 = m->out_rate > 0 ? m->phase : 0.0;
    int nout = 0, v, i;
    double t;
    float send0[GC_MIXER_SUBFRAME + 1];
    sfd &= 0x1FFFFFFF;

    /* Release offsets: the SFD header's voice mask (+0x04) names the voices
     * that stopped; each one's last mixed value is added to a per-mix offset
     * that then decays by 0xF850/0x10000 per subframe, so a voice cut off
     * mid-wave fades out instead of clicking (observed in
     * emulator recordings). The offset is a DC level on L/R. */
    {
        u32 mask = rd32(r, sfd + 4);
        int k;
        if (rd32(r, sfd + 0xC)) m->fx_seen++;
        m->base_prev[0] = m->base[0];
        m->base_prev[1] = m->base[1];
        for (v = 0; v < 32; v++)
            if (mask >> v & 1u)
                for (k = 0; k < 4; k++) m->base[k] += m->last[v][k];
        for (k = 0; k < 4; k++) m->base[k] *= 63568.0 / 65536.0;
    }

    for (t = tau0; t < GC_MIXER_SUBFRAME - 1e-9; t += ratio) nout++;
    if (nout > cap) nout = cap;
    memset(out, 0, (size_t)nout * 2 * sizeof(float));
    memset(send0, 0, sizeof send0);
    m->voices_last = 0;

    for (i = 0; i < nout; i++) {
        double tau = tau0 + i * ratio, w;
        /* N64 rate: constant per subframe like the original; host rate: ramp
         * from the previous level so the decay has no 115 Hz staircase */
        w = m->out_rate > 0 ? tau / GC_MIXER_SUBFRAME : 1.0;
        out[2 * i]     += (float)(m->base_prev[0] + (m->base[0] - m->base_prev[0]) * w);
        out[2 * i + 1] += (float)(m->base_prev[1] + (m->base[1] - m->base_prev[1]) * w);
    }

    /* surround feed of the previous subframe's cc0 send into L / -R */
    if (m->effects) {
        for (i = 0; i < nout; i++) {
            double tau = tau0 + i * ratio;
            int k = (int)tau;
            double f = tau - k, c0, c1;
            if (k >= GC_MIXER_SUBFRAME) k = GC_MIXER_SUBFRAME - 1;
            c0 = m->cc0_carry[k];
            c1 = k + 1 < GC_MIXER_SUBFRAME ? m->cc0_carry[k + 1] : c0;
            out[2 * i]     += (float)(c0 + (c1 - c0) * f);
            out[2 * i + 1] -= (float)(c0 + (c1 - c0) * f);
        }
    }

    for (v = 0; v < 32; v++) {
        u32 vp = sfd + 0x10 + (u32)v * 0x50;
        u32 outp = rd32(r, vp + 0x44);
        int n0 = rd16(r, vp + 0x24 + 8);
        if (n0 && (gc_mixer_voice_mask >> v & 1u)) {
            Src* s = &g_src;
            u8 bytes[MAXFR * 20 + 80];
            s16 book[128];
            u8 bookb[0x100];
            int len, fr0 = r[(vp + 0x3C) & 0x7FFFFF], fr1 = r[(vp + 0x3D) & 0x7FFFFF];
            int sk0 = r[(vp + 0x3E) & 0x7FFFFF], sk1 = r[(vp + 0x3F) & 0x7FFFFF];
            u32 tbl = rd32(r, vp + 0x40) & 0x1FFFFFFF;
            double pq = rd16(r, vp + 0x20) / 65536.0;
            double step = rd16(r, vp + 0x22) / 4096.0;
            double env[4], des[4], pos0, fc;
            int e, rst = rd16(r, vp + 0x4A);
            for (e = 0; e < 4; e++) {
                env[e] = (double)(s32)rd32(r, vp + 4 * e) / 65536.0 / 32768.0;
                des[e] = (double)(s32)rd32(r, vp + 0x10 + 4 * e) / 65536.0 / 32768.0;
            }
            for (i = 0; i < 0x100; i++) bookb[i] = r[(tbl + i) & 0x7FFFFF];
            musyx_load_codebook(bookb, book);
            gather(r, vp + 0x24, bytes, sizeof bytes, &len);
            if (fr0) s->na = decode_frames(bytes, len, book, fr0, sk0, s->a);
            else     s->na = decode_pcm(bytes, len, s->a, BUFS);
            s->nb = 0;
            if (fr1 || rd16(r, vp + 0x30 + 8)) {
                gather(r, vp + 0x30, bytes, sizeof bytes, &len);
                if (fr1) s->nb = decode_frames(bytes, len, book, fr1, sk1, s->b);
                else if (!fr0) s->nb = decode_pcm(bytes, len, s->b, BUFS);
            }
            s->end = rd16(r, vp + 0x48);
            s->restart_in_b = (rst & 0x8000) != 0;
            s->restart = rst & 0x7FFF;
            attach_history(s, m->tail[v], m->ntail[v]);

            /* position of DAC frame i: start + bias + (frac + i*step); +1 puts
             * the sample on the centre of the 4-tap window the RSP reads */
            pos0 = (double)(sk0 & 31) + rd16(r, vp + 0x4E) + gc_mixer_center_bias + pq;
            fc = step * ratio > 1.0 ? 1.0 / (step * ratio) : 1.0;
            for (i = 0; i < nout; i++) {
                double tau = tau0 + i * ratio;
                float x = interp(s, pos0 + step * tau, m->interp, fc);
                out[2 * i]     += (float)(x * (env[0] + des[0] * tau));
                out[2 * i + 1] += (float)(x * (env[1] + des[1] * tau));
            }
            if (gc_mixer_sat_mode == 1)
                for (i = 0; i < 2 * nout; i++) out[i] = out[i] > 32767.0f ? 32767.0f : out[i] < -32768.0f ? -32768.0f : out[i];
            if (m->effects) {
                for (i = 0; i < GC_MIXER_SUBFRAME; i++) {
                    float x = interp(s, pos0 + step * i, GC_MIX_INTERP_CUBIC, 1.0);
                    send0[i] += (float)(x * (env[2] + des[2] * i));
                }
            }
            {
                /* value of DAC frame 191 per mix (for the release offset) */
                float xl = interp(s, pos0 + step * (GC_MIXER_SUBFRAME - 1), GC_MIX_INTERP_CUBIC, 1.0);
                for (e = 0; e < 4; e++) {
                    double y = xl * (env[e] + des[e] * (GC_MIXER_SUBFRAME - 1));
                    m->last[v][e] = (float)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
                }
            }
            save_tail(s, m->tail[v], &m->ntail[v], pos0 + step * GC_MIXER_SUBFRAME);
            m->voices_last++;
        } else {
            m->ntail[v] = 0;
        }
        if (outp) break;
    }
    for (i = 0; i < GC_MIXER_SUBFRAME; i++) m->cc0_carry[i] = send0[i];
    /* The game's mix is s16: wherever the summed voices leave the s16 range the reference
     * output (the emulator's RSP) holds exactly 32767 / -32768 (98 % of its full-scale samples
     * coincide with a float sum outside s16; clamping them gives 1.4 k rms error there, s16
     * wrap-around 60 k). So the finished mix saturates to s16 here, before
     * the host's master gain (a volume control, 1.0 = N64 level). */
    for (i = 0; i < 2 * nout; i++) {
        float y = out[i];
        if (gc_mixer_sat_mode >= 0) y = y > 32767.0f ? 32767.0f : y < -32768.0f ? -32768.0f : y;
        out[i] = y / 32768.0f * m->gain;
    }
    if (m->out_rate > 0) {
        t = tau0 + nout * ratio;
        m->phase = t - GC_MIXER_SUBFRAME;
    }
    return nout;
}

int gc_mixer_render_task(GcMixer* m, const u8* r, u32 data_ptr, u32 nsfd, float* out, int cap)
{
    u32 s;
    int n = 0;
    for (s = 0; s < nsfd && s < 8; s++)
        n += gc_mixer_render_sfd(m, r, (data_ptr & 0x1FFFFFFF) + s * 0xA10u, out + 2 * n, cap - n);
    return n;
}
