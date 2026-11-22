/*
 * audio_sfd -- the SFD blocks of the emulated memory as native AudioBlocks.
 *
 * The MusyX engine writes the blocks of an audio task natively (hw_task_submit hands AudioBlocks to nat_audio_task_submit). The scheduler
 * scaffolding of audio_thread.c still passes a task whose blocks the emulated engine wrote as 0xA10-byte big-endian SFD blocks: this
 * file reads them into AudioBlocks for the mixer.
 *
 * ROM: none (C helper)
 */
#include "../runtime/pp_rt.h"
#include "../native/types.h"
#include "audio_out.h"
#include <string.h>

/* An SFD block the emulated engine wrote (0xA10 bytes of big-endian words at the physical address `sfd`) as an AudioBlock. */
static AudioLoop loop_marker;

static void block_from_memory(u32 sfd, AudioBlock *b)
{
    int v, k;

    memset(b, 0, sizeof *b);
    sfd |= 0x80000000u;
    b->count = pp_ld_u16(sfd);
    b->sample = pp_ld_u16(sfd + 2);
    b->changed = pp_ld_u32(sfd + 4);
    b->work = pp_ld_u32(sfd + 8);
    b->loop = pp_ld_u32(sfd + 0xC) ? &loop_marker : NULL;
    for (v = 0; v < 32; v++) {
        u32 vp = sfd + 0x10 + (u32)v * 0x50;
        AudioCmd *c = &b->cmd[v];

        for (k = 0; k < 4; k++) {
            c->start[k] = pp_ld_u32(vp + 4u * (u32)k);
            c->step[k] = pp_ld_u32(vp + 0x10 + 4u * (u32)k);
        }
        c->phase = pp_ld_u16(vp + 0x20);
        c->rate = pp_ld_u16(vp + 0x22);
        for (k = 0; k < 2; k++) {
            u32 pc = vp + 0x24 + 12u * (u32)k;

            c->pieces[k].ram[0] = pp_ld_u32(pc);
            c->pieces[k].ram[1] = pp_ld_u32(pc + 4);
            c->pieces[k].len[0] = pp_ld_u16(pc + 8);
            c->pieces[k].len[1] = pp_ld_u16(pc + 10);
        }
        c->blocks_a = pp_ld_u8(vp + 0x3C);
        c->blocks_b = pp_ld_u8(vp + 0x3D);
        c->skip_a = pp_ld_u8(vp + 0x3E);
        c->skip_b = pp_ld_u8(vp + 0x3F);
        c->codebook = pp_ld_u32(vp + 0x40);
        c->output = pp_ld_u32(vp + 0x44);
        c->end_a = pp_ld_u16(vp + 0x48);
        c->end_b = pp_ld_u16(vp + 0x4A);
        c->step_len = pp_ld_u16(vp + 0x4C);
        c->loop_skip = pp_ld_u16(vp + 0x4E);
    }
}

/* Synthesises the `n` SFD blocks at the physical address `data` of the emulated memory through the mixer. */
s32 gc_audio_submit_sfd(u32 data, u32 n)
{
    static AudioBlock blocks[8];
    u32 b;

    if (n > 8)
        n = 8;
    for (b = 0; b < n; b++)
        block_from_memory((data & 0x1FFFFFFFu) + b * 0xA10u, &blocks[b]);
    return gc_audio_submit_task(blocks, n);
}
