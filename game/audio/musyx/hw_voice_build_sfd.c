/*
 * hw_voice_build_sfd — MusyX hardware layer: builds the RSP command record
 * for one active voice.
 *
 * Appends a 0x50-byte record to the current command block for the 104-byte
 * voice record `a0`, and moves the request cursor on (0x80038030). It works
 * out how many source samples this subframe needs (pitch * 192 / 4096, plus
 * 6) and the integer play position, then splits the read into one or two
 * pieces depending on whether it runs past the loop end, wraps, or hits the
 * end of a one-shot. For ADPCM data (format 3: 64-sample blocks of 0x28
 * bytes after a 0x100-byte codebook) or PCM16 (format 0) it records the
 * source addresses and lengths, going through hw_sample_cache_resolve() for
 * streamed samples (flag bit 0) and pp_hw_codebook_fetch() for the codebook, or
 * pointing straight into RAM otherwise. It then steps the envelope with
 * hw_env_update(), converts the four voice gains into the record's start
 * values and per-frame steps (the steps are skipped for a voice that has
 * only just started), stores the pitch and sub-sample phase, bumps the
 * block's command count, advances the voice with hw_voice_advance() and
 * stores the resulting active state in the voice.
 *
 * ROM: 0x80012D18 (3148 bytes)
 * Native: the voice is an AudioState of audio_voices, the command an AudioCmd of the current AudioBlock (spec: start / step gains, phase, rate, the two
 * AudioPieces, block counts, skips, codebook, end positions). The frame of the original (0x78 bytes: the piece lengths, the phases, the active state byte) is
 * locals. The two read pieces are (start, length) pairs A / B and, for a read that wraps, D / C; `marker` is -1 for a read inside the loop or the sample, -2
 * for the end of a one-shot, otherwise the offset where the loop restarts. A sample's `unk_2c` is its base, a SampleSource word (read from the voice, added to
 * the piece offsets, handed on to the cache). The PCM format keeps two u16 lengths in the word that the ADPCM format uses for the codebook address
 * (`codebook`, high and low half). A voice format other than 0 and 3 leaves the original reading frame words it never wrote (nothing is defined for it): the
 * halves of the command it would have used are 0 here. f64_trunc_u32 is the truncation of the double (pp_f64_trunc_u32), the data-cache hint the end of the
 * command's cursor pair (pp_dcache_create_dirty_range): both are the recorded calls under the harness.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_voice_build_sfd(AudioState *voice, u32 unused, u32 bit_index);
void pp_hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag);
u32 pp_hw_codebook_fetch(u32 id);
void pp_hw_env_update(AudioState *audio, u16 samples, u8 *active);
void pp_hw_voice_advance(AudioState *audio, u16 samples);
f64 pp_f64_trunc_u32(f64 value);
u32 pp_dcache_create_dirty_range(u32 a0, u32 a1);

#define USED (*hw.sfd_used_ptr)
#define SUBFRAME 0xC0u                   /* frames of a subframe: the sample count handed to the envelope and voice steps */
#define FRAME_SIZE 0x78                  /* the original's PP_ROM frame: the active state byte at 0x6B */
#define STATE_OFFSET 0x6B

/* block `k` of the current command buffer (the same helper as hw_subframe_build: the blocks are 2576 bytes apart) */
static AudioBlock *audio_block(u32 k)
{
    return (AudioBlock *)nat_obj_at(NAT_SID_AudioBlock, MX_ADDR(hw.sfd_current) + k * 2576u);
}

/* the halves of the word the PCM format reads as two lengths (big-endian: the first length is the high half) */
static void half_hi(u32 *word, u16 v) { *word = (*word & 0x0000FFFFu) | ((u32)v << 16); }
static void half_lo(u32 *word, u16 v) { *word = (*word & 0xFFFF0000u) | v; }

/* the gain of input k of the voice: the halfword times the voice's value, truncated to a halfword */
static s16 gain16(const AudioState *voice, s32 k)
{
    s16 raw;

    switch (k) {
    case 0: raw = (s16)voice->value40; break;
    case 1: raw = (s16)voice->value42; break;
    case 2: raw = (s16)voice->value44; break;
    default: raw = (s16)voice->value46; break;
    }
    return (s16)pp_f2i_s32((f32)(s32)raw * voice->value);
}

/* the piece lookup of a streamed sample (one registry call under the harness) */
static void pieces_resolve(AudioPieces *out, u32 offset, u32 length, u32 base)
{
    NAT_CALL(hw_sample_cache_resolve(nat_map_n64(out), offset, length, base), pp_hw_sample_cache_resolve(out, offset, length, base));
}

/* the byte of the original's frame that a replayed callee gets the address of */
static u8 frame_byte_get(u32 n64)
{
    return (u8)(*nat_cell(n64 & ~3u) >> (24u - 8u * (n64 & 3u)));
}

void pp_hw_voice_build_sfd(AudioState *voice, u32 unused, u32 bit_index)
{
    AudioBlock *block = audio_block(USED);
    AudioCmd *cmd = &NAT_AT(block->cmd, block->count);
    const u32 base = voice->unk_2c;
    u32 length_pos;                  /* n: samples of this read (the sub-frame's pitch step and 6 more) */
    u32 pos;                         /* the integer play position */
    u32 a3;                          /* the loop end */
    u32 loop_len;
    u32 A;                           /* start of the first piece */
    u32 B;                           /* its length less the 6 samples of lead-in */
    u32 C = 0;                       /* the length of the second piece (a wrapped read) less the lead-in, 0: none */
    u32 D = 0;                       /* its start */
    u32 marker;
    u32 t5 = 0;
    u32 len_a;                       /* B + 6 */
    u32 len_b = 0;                   /* C + 6 */
    u32 t1;                          /* the phase of the first piece within its unit */
    u32 q = 0;                       /* the phase of the second piece within its unit */
    u8 state = 2;                    /* the new active state of the voice (the original's frame byte) */
    f64 f0;
    u32 k;

    (void)unused;
    hw.cmd_cursor = hw.cmd_cursor + 0x50;
    NAT_CALL(hw.cmd_cursor_aligned = dcache_create_dirty_range(hw.cmd_cursor_aligned, hw.cmd_cursor),
             hw.cmd_cursor_aligned = pp_dcache_create_dirty_range(hw.cmd_cursor_aligned, hw.cmd_cursor));
    length_pos = (((u32)voice->rate * 192u + 0xFFFu) >> 12) + 6;
    NAT_CALL(f0 = f64_trunc_u32(voice->position), f0 = pp_f64_trunc_u32(voice->position));
    loop_len = voice->loop_length;
    a3 = voice->loop_start + voice->loop_length;
    pos = pp_f2i_u32(f0);
    if (loop_len != 0 && (voice->held != 0 || voice->stop_loop == 0) && !(a3 < pos)) {
        if (!(a3 < pos + length_pos)) {
            A = pos;
            B = length_pos - 6;
            marker = (u32)-1;
        } else {
            u32 lp = voice->loop_start;
            u32 wrapped = length_pos - a3 + pos;     /* samples of the read past the loop end */

            if (!(lp < pos)) {
                A = pos;
                B = voice->loop_start - pos + voice->loop_length;
                marker = voice->loop_start - pos;
            } else if (loop_len < wrapped || !(wrapped < pos - lp)) {
                A = lp;
                t5 = pos - lp;
                B = voice->loop_length;
                marker = 0;
            } else {
                B = a3 - pos;
                A = pos;
                C = wrapped - 6;
                marker = 0;
                D = voice->loop_start;
            }
        }
    } else {
        marker = (u32)-1;
        if (!(pos + length_pos < voice->length)) {
            A = pos;
            B = voice->length - pos + 0x20;
            marker = (u32)-2;
            state = 0;
        } else {
            A = pos;
            B = length_pos - 6;
        }
    }
    len_a = B + 6;
    if (C != 0)
        len_b = C + 6;

    if (voice->format == 0) {
        /* PCM16: two bytes a sample; a piece starts on a word of samples */
        if (C == 0) {
            cmd->pieces[1].ram[0] = 0;
            half_lo(&cmd->codebook, 0);
        } else {
            u32 phase = D & 3;

            if (voice->flags & 1) {
                pieces_resolve(&cmd->pieces[1], ((D & 0xFFFCu) << 1) + base, ((len_b + phase + 3) & 0xFFFCu) << 1, base);
            } else {
                cmd->pieces[1].ram[0] = ((D & 0xFFFCu) << 1) + base;
                cmd->pieces[1].len[1] = 0;
                cmd->pieces[1].len[0] = (u16)(((len_b + phase + 3) & 0xFFFCu) << 1);
            }
            half_lo(&cmd->codebook, (u16)len_b);
            cmd->skip_b = (u8)phase;
            q = phase;
        }
        t1 = A & 3;
        if (voice->flags & 1) {
            pieces_resolve(&cmd->pieces[0], ((A & 0xFFFCu) << 1) + base, ((len_a + t1 + 3) & 0xFFFCu) << 1, base);
        } else {
            cmd->pieces[0].ram[0] = ((A & 0xFFFCu) << 1) + base;
            cmd->pieces[0].len[1] = 0;
            cmd->pieces[0].len[0] = (u16)(((len_a + t1 + 3) & 0xFFFCu) << 1);
        }
        cmd->blocks_a = 0;
        cmd->skip_a = (u8)t1;
        half_hi(&cmd->codebook, (u16)len_a);
    } else if (voice->format == 3) {
        /* ADPCM: blocks of 64 samples in 0x28 bytes after the 0x100-byte codebook; a piece is read in half blocks */
        u32 t0;
        u32 t2;

        if (C == 0) {
            cmd->pieces[1].ram[0] = 0;
            cmd->blocks_b = 0;
        } else {
            t0 = D & 0x3F;
            t1 = t0 & 0x1F;
            if (voice->flags & 1) {
                pieces_resolve(&cmd->pieces[1], (D >> 6) * 0x28u + base + 0x100, ((((len_b + t1 + 0x1F) >> 5) + (t0 >> 5) + 1) >> 1) * 0x28u, base + 0x100);
            } else {
                cmd->pieces[1].ram[0] = (D >> 6) * 0x28u + base + 0x100;
                cmd->pieces[1].len[1] = 0;
                cmd->pieces[1].len[0] = (u16)(((((len_b + t1 + 0x1F) >> 5) + (t0 >> 5) + 1) >> 1) * 0x28u);
            }
            cmd->skip_b = (u8)t0;
            cmd->blocks_b = (u8)((len_b + t1 + 0x1F) >> 5);
            q = t1;
        }
        t0 = A & 0x3F;
        t2 = t0 & 0x1F;
        if (voice->flags & 1) {
            pieces_resolve(&cmd->pieces[0], (A >> 6) * 0x28u + base + 0x100, ((((len_a + t2 + 0x1F) >> 5) + (t0 >> 5) + 1) >> 1) * 0x28u, base + 0x100);
            NAT_CALL(cmd->codebook = hw_codebook_fetch(base), cmd->codebook = pp_hw_codebook_fetch(base));
        } else {
            cmd->pieces[0].ram[0] = (A >> 6) * 0x28u + base + 0x100;
            cmd->pieces[0].len[1] = 0;
            cmd->pieces[0].len[0] = (u16)(((((len_a + t2 + 0x1F) >> 5) + (t0 >> 5) + 1) >> 1) * 0x28u);
            cmd->codebook = base;
        }
        cmd->skip_a = (u8)t0;
        t1 = t2 & 0xFFFFu;
        cmd->blocks_a = (u8)((len_a + t1 + 0x1F) >> 5);
    } else {
        t1 = 0;
    }

    cmd->loop_skip = (u16)t5;
    if (marker == (u32)-1) {
        cmd->end_a = 0x4000;
    } else if (marker == (u32)-2) {
        cmd->end_a = (u16)(B + t1);
        cmd->end_b = (u16)(B + t1 - 0x20);
    } else {
        cmd->end_a = (u16)(B + t1);
        if (cmd->pieces[1].ram[0] != 0)
            cmd->end_b = (u16)((q + marker) | 0x8000u);
        else
            cmd->end_b = (u16)(t1 + marker);
    }
    voice->bit_index = (u8)bit_index;
    NAT_CALL((nat_stage_bytes(NAT_FRAME_ADDR(FRAME_SIZE, STATE_OFFSET), &state, 1), hw_env_update(nat_map_n64(voice), SUBFRAME, NAT_FRAME_ADDR(FRAME_SIZE, STATE_OFFSET))),
             pp_hw_env_update(voice, SUBFRAME, &state),
             state = frame_byte_get(NAT_FRAME_ADDR(FRAME_SIZE, STATE_OFFSET)));
    if (voice->active == 1) {
        for (k = 0; k < 4; k++) {
            s32 g = gain16(voice, (s32)k);

            voice->fields18[k] = (u16)g;
            cmd->start[k] = (u32)g << 16;
        }
        for (k = 0; k < 4; k++)
            cmd->step[k] = 0;
    } else {
        for (k = 0; k < 4; k++)
            cmd->start[k] = (u32)(s32)(s16)voice->fields18[k] << 16;
        for (k = 0; k < 4; k++) {
            s32 g = gain16(voice, (s32)k);

            voice->fields18[k] = (u16)g;
            cmd->step[k] = (u32)pp_div_s32((s32)(((u32)g << 16) - cmd->start[k]), 192);
        }
    }
    cmd->rate = voice->rate;
    NAT_CALL(f0 = f64_trunc_u32(voice->position), f0 = pp_f64_trunc_u32(voice->position));
    cmd->phase = (u16)pp_f2i_u32((voice->position - f0) * 65536.0);
    cmd->output = 0;
    cmd->step_len = (u16)(len_a * ((u32)voice->rate << 4) + cmd->phase);
    block = audio_block(USED);
    block->count = (u16)(block->count + 1);
    NAT_CALL(hw_voice_advance(nat_map_n64(voice), SUBFRAME), pp_hw_voice_advance(voice, SUBFRAME));
    voice->active = state;
}

PPRet pp_thunk_hw_voice_build_sfd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_hw_voice_build_sfd((AudioState *)nat_ptr(a[0].v.i), a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_build_sfd = { "hw_voice_build_sfd", 0x80012D18u, "iii", 'v', 32, pp_thunk_hw_voice_build_sfd, 'o' };
