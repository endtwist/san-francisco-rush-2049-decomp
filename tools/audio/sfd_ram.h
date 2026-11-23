/*
 * sfd_ram.h -- the audio tools' bridge from an emulator RDRAM image to the mixer.
 *
 * The mixer (game/audio/mixer.h) renders the native AudioBlocks the MusyX engine hands to the platform layer and reads sample bytes through
 * gc_mixer_sample_bytes. The tools replay recordings: the engine's blocks are the 0xA10-byte big-endian SFD blocks of an RDRAM image. These
 * helpers turn one into an AudioBlock and point the sample reader at the image. Tool code only; the game does not include it.
 */
#ifndef TOOLS_AUDIO_SFD_RAM_H
#define TOOLS_AUDIO_SFD_RAM_H

#include <string.h>
#include "pp_rt.h"
#include "../../game/native/types.h"   /* AudioBlock, AudioCmd, AudioLoop */
#include "../../game/audio/mixer.h"

static const u8 *sfd_ram_image;
static AudioLoop sfd_ram_loop_marker;

static u32 sfd_ram_u32(const u8 *r, u32 a)
{
    a &= 0x7FFFFF;
    return (u32)r[a] << 24 | (u32)r[a + 1] << 16 | (u32)r[a + 2] << 8 | r[a + 3];
}

static u16 sfd_ram_u16(const u8 *r, u32 a)
{
    a &= 0x7FFFFF;
    return (u16)(r[a] << 8 | r[a + 1]);
}

static const u8 *sfd_ram_bytes(u32 phys, u32 n)
{
    (void)n;
    return sfd_ram_image + (phys & 0x7FFFFF);
}

/* the image the mixer reads sample bytes from */
static void sfd_ram_use(const u8 *rdram)
{
    sfd_ram_image = rdram;
    gc_mixer_sample_bytes = sfd_ram_bytes;
}

/* the SFD block at physical address `sfd` of the image as an AudioBlock */
static void sfd_ram_block(const u8 *r, u32 sfd, AudioBlock *b)
{
    int v, k;

    memset(b, 0, sizeof *b);
    sfd &= 0x1FFFFFFF;
    b->count = sfd_ram_u16(r, sfd);
    b->sample = sfd_ram_u16(r, sfd + 2);
    b->changed = sfd_ram_u32(r, sfd + 4);
    b->work = sfd_ram_u32(r, sfd + 8);
    b->loop = sfd_ram_u32(r, sfd + 0xC) ? &sfd_ram_loop_marker : NULL;
    for (v = 0; v < 32; v++) {
        u32 vp = sfd + 0x10 + (u32)v * 0x50;
        AudioCmd *c = &b->cmd[v];

        for (k = 0; k < 4; k++) {
            c->start[k] = sfd_ram_u32(r, vp + 4u * (u32)k);
            c->step[k] = sfd_ram_u32(r, vp + 0x10 + 4u * (u32)k);
        }
        c->phase = sfd_ram_u16(r, vp + 0x20);
        c->rate = sfd_ram_u16(r, vp + 0x22);
        for (k = 0; k < 2; k++) {
            u32 pc = vp + 0x24 + 12u * (u32)k;

            c->pieces[k].ram[0] = sfd_ram_u32(r, pc);
            c->pieces[k].ram[1] = sfd_ram_u32(r, pc + 4);
            c->pieces[k].len[0] = sfd_ram_u16(r, pc + 8);
            c->pieces[k].len[1] = sfd_ram_u16(r, pc + 10);
        }
        c->blocks_a = r[(vp + 0x3C) & 0x7FFFFF];
        c->blocks_b = r[(vp + 0x3D) & 0x7FFFFF];
        c->skip_a = r[(vp + 0x3E) & 0x7FFFFF];
        c->skip_b = r[(vp + 0x3F) & 0x7FFFFF];
        c->codebook = sfd_ram_u32(r, vp + 0x40);
        c->output = sfd_ram_u32(r, vp + 0x44);
        c->end_a = sfd_ram_u16(r, vp + 0x48);
        c->end_b = sfd_ram_u16(r, vp + 0x4A);
        c->step_len = sfd_ram_u16(r, vp + 0x4C);
        c->loop_skip = sfd_ram_u16(r, vp + 0x4E);
    }
}

/* gc_mixer_render_block / gc_mixer_render_task over the image */
static int sfd_ram_render_sfd(GcMixer *m, const u8 *r, u32 sfd, float *out, int cap)
{
    static AudioBlock b;

    sfd_ram_use(r);
    sfd_ram_block(r, sfd, &b);
    return gc_mixer_render_block(m, &b, out, cap);
}

static int sfd_ram_render_task(GcMixer *m, const u8 *r, u32 data_ptr, u32 nsfd, float *out, int cap)
{
    u32 s;
    int n = 0;

    for (s = 0; s < nsfd && s < 8; s++)
        n += sfd_ram_render_sfd(m, r, (data_ptr & 0x1FFFFFFF) + s * 0xA10u, out + 2 * n, cap - n);
    return n;
}

#endif
