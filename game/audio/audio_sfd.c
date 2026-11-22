/*
 * audio_sfd -- the SFD blocks of the emulated memory as native AudioBlocks.
 *
 * The MusyX engine writes the blocks of an audio task natively (hw_task_submit hands AudioBlocks to nat_audio_task_submit). The scheduler
 * scaffolding of audio_thread.c still passes a task whose blocks the emulated engine wrote as 0xA10-byte big-endian SFD blocks: this
 * file reads them into AudioBlocks for the mixer: the bytes of a block are copied from the address view once and decoded as bytes.
 *
 * ROM: none (C helper)
 */
#include "../runtime/pp_rt.h"
#include "../native/types.h"
#include "../native/nat.h"
#include "../native/nat_view.h"
#include "audio_out.h"
#include <string.h>

/* big-endian fields of a block's bytes */
static u16 be16(const u8 *p) { return (u16)(((u32)p[0] << 8) | p[1]); }
static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

/* An SFD block the emulated engine wrote (SFD_BLOCK_BYTES bytes of big-endian words) as an AudioBlock. */
static AudioLoop loop_marker;

#define SFD_BLOCK_BYTES 0xA10u
#define SFD_VOICES 32
#define SFD_VOICE_BYTES 0x50u

static void block_from_bytes(const u8 *sfd, AudioBlock *b)
{
    int v, k;

    memset(b, 0, sizeof *b);
    b->count = be16(sfd);
    b->sample = be16(sfd + 2);
    b->changed = be32(sfd + 4);
    b->work = be32(sfd + 8);
    b->loop = be32(sfd + 0xC) ? &loop_marker : NULL;
    for (v = 0; v < SFD_VOICES; v++) {
        const u8 *vp = sfd + 0x10 + (u32)v * SFD_VOICE_BYTES;
        AudioCmd *c = &b->cmd[v];

        for (k = 0; k < 4; k++) {
            c->start[k] = be32(vp + 4u * (u32)k);
            c->step[k] = be32(vp + 0x10 + 4u * (u32)k);
        }
        c->phase = be16(vp + 0x20);
        c->rate = be16(vp + 0x22);
        for (k = 0; k < 2; k++) {
            const u8 *pc = vp + 0x24 + 12u * (u32)k;

            c->pieces[k].ram[0] = be32(pc);
            c->pieces[k].ram[1] = be32(pc + 4);
            c->pieces[k].len[0] = be16(pc + 8);
            c->pieces[k].len[1] = be16(pc + 10);
        }
        c->blocks_a = vp[0x3C];
        c->blocks_b = vp[0x3D];
        c->skip_a = vp[0x3E];
        c->skip_b = vp[0x3F];
        c->codebook = be32(vp + 0x40);
        c->output = be32(vp + 0x44);
        c->end_a = be16(vp + 0x48);
        c->end_b = be16(vp + 0x4A);
        c->step_len = be16(vp + 0x4C);
        c->loop_skip = be16(vp + 0x4E);
    }
}

/* Synthesises the `n` SFD blocks at the physical address `data` of the emulated memory through the mixer. */
s32 gc_audio_submit_sfd(u32 data, u32 n)
{
    static AudioBlock blocks[8];
    u32 b;

    if (n > 8)
        n = 8;
    for (b = 0; b < n; b++) {
        u8 raw[SFD_BLOCK_BYTES];

        nat_bytes_in(raw, 0x80000000u | ((data & 0x1FFFFFFFu) + b * SFD_BLOCK_BYTES), SFD_BLOCK_BYTES);
        block_from_bytes(raw, &blocks[b]);
    }
    return gc_audio_submit_task(blocks, n);
}
