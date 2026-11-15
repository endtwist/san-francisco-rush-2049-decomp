/* gamecore/audio/mixer.h — high-level MusyX v1 mixer (docs/063).
 *
 * Replaces the RSP audio microcode stage (task type 2, ucode 0x8002A050) with
 * a host synthesiser: it reads the voice state the CPU-side MusyX engine
 * wrote into the RDRAM mirror for one audio task (the SFD blocks at the task's
 * data_ptr, layout in musyx_rsp.h) and synthesises directly at the host output
 * rate (e.g. 48 kHz): ADPCM decode of the sample-cache bytes each voice points
 * at (catsrc), resample at the voice pitch with a windowed-sinc interpolator,
 * apply the four per-voice envelope ramps (left, right and the two effect
 * sends) and mix. No RSP command list or DMEM layout is reproduced.
 *
 * Everything is read from the RDRAM image passed in (gc_rdram in the game):
 * the sample bytes are the cache lines the engine streamed from resource 9
 * (samp), the codebooks are the engine's codebook-cache copies. Nothing
 * ROM-derived is compiled in.
 *
 * Validation (tools/audio/rec, docs/063): against emulator recordings of the
 * same tasks, rendered by the reference HLE (GPL; comparison only, no code
 * copied) — per-subframe correlation/SNR at the N64 rate, and onset timing,
 * pitch, envelope and spectral similarity at 48 kHz.
 */
#ifndef GAMECORE_AUDIO_MIXER_H
#define GAMECORE_AUDIO_MIXER_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* N64 DAC rate Rush programs (dacrate 2207, NTSC clock 48681812 / 2208). */
#define GC_MIXER_N64_RATE      22047.0
#define GC_MIXER_SUBFRAME      192          /* DAC frames per SFD block */

enum {
    GC_MIX_INTERP_CUBIC = 0,   /* 4-point cubic (closest to the RSP's 4-tap kernel) */
    GC_MIX_INTERP_SINC  = 1,   /* 16-tap Kaiser-windowed sinc, band-limited (default) */
};

typedef struct {
    double out_rate;       /* host rate; 0 = exactly 192 frames per SFD (N64 rate) */
    int    interp;         /* GC_MIX_INTERP_* */
    double phase;          /* output-time carry between SFDs, in output frames */
    float  gain;           /* master gain applied to the float output (1.0 = N64 level) */
    int    effects;        /* 1 = model the effect sends (cc0 surround feed); 0 = dry */
    float  cc0_carry[GC_MIXER_SUBFRAME];   /* previous subframe's cc0 send (N64 rate) */
    double base[4];        /* release offsets {L, R, cc0, e50} (see mixer.c) */
    double base_prev[2];   /* L/R offset of the previous subframe (48 kHz ramp) */
    float  last[32][4];    /* last mixed value of each voice slot, per mix */
    s16    tail[32][512];  /* per slot: samples traversed in the previous subframe */
    int    ntail[32];      /*   (history for the interpolator across subframes) */
    unsigned fx_seen;      /* SFDs with a delay-effect pointer (not modelled; docs/063) */
    int    voices_last;    /* voices mixed in the last SFD (diagnostics) */
} GcMixer;

void gc_mixer_init(GcMixer* m, double out_rate, int interp);

/* Render one SFD block at physical address `sfd` of the big-endian RDRAM
 * image. Writes interleaved float L,R frames (full scale = 1.0) to `out` and
 * returns the frame count (192 at out_rate 0; ~418/419 at 48 kHz). `cap` is
 * the capacity of `out` in frames. */
int gc_mixer_render_sfd(GcMixer* m, const u8* rdram, u32 sfd, float* out, int cap);

/* Render a whole audio task: `nsfd` SFD blocks from data_ptr (OSTask
 * data_ptr / data_size). Returns frames written. */
int gc_mixer_render_task(GcMixer* m, const u8* rdram, u32 data_ptr, u32 nsfd, float* out, int cap);

#ifdef __cplusplus
}
#endif
#endif
