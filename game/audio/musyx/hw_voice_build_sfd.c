/* game/audio/musyx/hw_voice_build_sfd.c — HAND decompilation (MusyX: one voice -> SFD).
 *   function : hw_voice_build_sfd   ROM addr 0x80012D18   size 3148
 *   why      : no usable C candidate (the BT02 attempt is a host-behaviour sketch); written from the
 *              disassembly (tools/port2/musyx/mdisasm.py hw_voice_build_sfd).
 *   what     : called by hw_subframe_build for every active voice state (a0 = 104-byte record at
 *              u32 0x80038294 + 104 * i, a1 = samples (unused), a2 = output slot): appends one
 *              0x50-byte voice to the current SFD block (u32 0x800382D0 + 0xA10 * u16 [u32
 *              0x800382D4]; voice n at +0x10 + 0x50 * n, n = u16 block +0), i.e. the record the
 *              high-level mixer consumes (docs/063 sec. 2):
 *                - DMA pointer bump: u32 0x80038030 += 0x50, u32 0x80038034 =
 *                  dcache_create_dirty_range(old 0x80038034, new 0x80038030) (cache line walk);
 *                - frames needed this subframe n = ((u16 +4 pitch * 192 + 0xFFF) >> 12) + 6;
 *                  position p = (u32)floor(f64 +8) (f64_trunc_u32);
 *                - loop (+0x34 loop start, +0x38 loop length, +0x01 held, +0x3C): one-shot
 *                  window / window inside the loop / loop wrap (second piece = loop start) /
 *                  end of a one-shot (+0x30 length, tail +0x20, result byte 0);
 *                - sample pieces: +0x5D format 3 = ADPCM (64-sample blocks of 0x28 bytes after
 *                  the 0x100-byte codebook, resident flag +2 bit 0 -> hw_sample_cache_resolve streams
 *                  them into cache lines, codebook via hw_codebook_fetch) or 0 = PCM16 (bytes = 2 *
 *                  samples); other formats leave the frame's +0x3C/+0x3E slots unwritten and
 *                  read them back (the ROM's uninitialised locals, kept in the ROM frame);
 *                - +0x48 end / +0x4A restart (bit 15: second piece) / +0x4E bias;
 *                - envelope hw_env_update(a0, 192, &result) (result: 2 = playing);
 *                - gains: 4 x s16 (+0x40.. x f32 +0x4C) -> voice env[4] (<< 16) and per-frame
 *                  steps (difference / 192) unless the state just started (+0 == 1);
 *                - +0x22 pitch, +0x20 phase = frac(+8) * 65536, +0x4C = n * pitch * 16 + phase;
 *                - block count += 1, hw_voice_advance(a0, 192), state +0 = result.
 *              Locals live in the ROM's 0x78-byte frame at the ROM offsets (sp+0x6B is passed
 *              by address; +0x3C/+0x3E are read uninitialised on the unknown-format path).
 */
#include "pp_rt.h"

#define BLOCK() (pp_ld_u32(0x800382D0u) + (u32)pp_ld_u16(pp_ld_u32(0x800382D4u)) * 0xA10u)

static void dma_pieces(u32 fp, u32 dst, u32 a1, u32 a2, u32 a3, u32 v1, u32 t4, u32 t5)
{
    pp_st_u32(fp + 0x50, t5);
    pp_st_u32(fp + 0x4C, t4);
    pp_st_u32(fp + 0x40, v1);
    pp_call_v(0x80012730u, "iiii", "hw_sample_cache_resolve", 4, pp_ai(dst), pp_ai(a1), pp_ai(a2), pp_ai(a3));
}

/* trunc.w.s of (f32)(s16) x f32 -> s16 */
static s32 gain16(u32 s0, u32 k)
{
    f32 p = (f32)(s32)pp_ld_s16(s0 + 0x40 + 2 * k) * pp_ld_f32(s0 + 0x4C);
    return (s16)pp_f2i_s32(p);
}

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_hw_voice_build_sfd(u32 a0, u32 a1, u32 a2)
{
    PP_FRAME_ROM(fp, 0x78);
    const u32 s0 = a0;
    u32 v1, v0, n, t0, a3, t1 = 0, t2, t4, t5, sp54, sp58, sp5C, sp44, sp48 = 0, sp60 = 0, q;
    f64 f0;
    (void)a1;

    v0 = BLOCK();
    v1 = v0 + pp_ld_u16(v0) * 0x50u + 0x10;
    {
        u32 na = pp_ld_u32(0x80038030u) + 0x50;
        pp_st_u32(0x80038030u, na);
        pp_st_u32(fp + 0x40, v1);
        pp_st_u32(0x80038034u, pp_call_i(0x8002C5E0u, "ii", "dcache_create_dirty_range", 2,
                                              pp_ai(pp_ld_u32(0x80038034u)), pp_ai(na)));
    }
    n = ((pp_ld_u16(s0 + 4) * 192u + 0xFFFu) >> 12) + 6;
    pp_st_u32(fp + 0x74, n);
    f0 = pp_call_d(0x8001E688u, "d", "f64_trunc_u32", 1, pp_ad(pp_ld_f64(s0 + 8)));
    pp_st_u8(fp + 0x6B, 2);
    t0 = pp_ld_u32(s0 + 0x38);
    a3 = pp_ld_u32(s0 + 0x34) + pp_ld_u32(s0 + 0x38);
    t5 = 0;
    if (t0 != 0 && (pp_ld_u8(s0 + 1) != 0 || pp_ld_u32(s0 + 0x3C) == 0) &&
        !(a3 < (v0 = pp_f2i_u32(f0)))) {
        if (!(a3 < v0 + n)) {
            sp5C = v0; sp54 = n - 6; sp58 = 0; t4 = (u32)-1;
        } else {
            u32 lp = pp_ld_u32(s0 + 0x34), a2w = n - a3 + v0;
            if (!(lp < v0)) {
                sp5C = v0; sp58 = 0;
                sp54 = pp_ld_u32(s0 + 0x34) - v0 + pp_ld_u32(s0 + 0x38);
                t5 = 0;
                t4 = pp_ld_u32(s0 + 0x34) - v0;
            } else if (t0 < a2w || !(a2w < v0 - lp)) {
                sp5C = lp;
                t5 = v0 - lp;
                sp58 = 0; t4 = 0;
                sp54 = pp_ld_u32(s0 + 0x38);
            } else {
                sp54 = a3 - v0; sp5C = v0;
                sp58 = a2w - 6; t4 = 0;
                sp60 = pp_ld_u32(s0 + 0x34);
                pp_st_u32(fp + 0x60, sp60);
            }
        }
    } else {
        t5 = 0; t4 = (u32)-1;
        v0 = pp_f2i_u32(f0);
        if (!(v0 + n < pp_ld_u32(s0 + 0x30))) {
            sp5C = v0; t5 = 0; sp58 = 0;
            sp54 = pp_ld_u32(s0 + 0x30) - v0 + 0x20;
            t4 = (u32)-2;
            pp_st_u8(fp + 0x6B, 0);
        } else {
            sp5C = v0; sp54 = n - 6; sp58 = 0;
        }
    }
    pp_st_u32(fp + 0x5C, sp5C); pp_st_u32(fp + 0x54, sp54); pp_st_u32(fp + 0x58, sp58);
    sp44 = sp54 + 6;
    pp_st_u32(fp + 0x44, sp44);
    if (sp58 != 0) {
        sp48 = sp58 + 6;
        pp_st_u32(fp + 0x48, sp48);
    } else {
        sp48 = pp_ld_u32(fp + 0x48);   /* only read when sp58 != 0 */
    }
    sp60 = pp_ld_u32(fp + 0x60);

    if (pp_ld_u16(s0 + 2) & 1) {                       /* resident sample: stream pieces */
        u32 fmt = pp_ld_u8(s0 + 0x5D);
        if (fmt == 0) {
            if (sp58 == 0) {
                pp_st_u32(v1 + 0x30, 0);
                pp_st_u16(v1 + 0x42, 0);
            } else {
                u32 base = pp_ld_u32(s0 + 0x2C);
                t0 = sp60 & 3;
                pp_st_u16(fp + 0x3C, (u16)t0);
                dma_pieces(fp, v1 + 0x30, ((sp60 & 0xFFFC) << 1) + base, ((sp48 + t0 + 3) & 0xFFFC) << 1,
                           base, v1, t4, t5);
                v1 = pp_ld_u32(fp + 0x40); t4 = pp_ld_u32(fp + 0x4C); t5 = pp_ld_u32(fp + 0x50);
                pp_st_u16(v1 + 0x42, (u16)pp_ld_u32(fp + 0x48));
                pp_st_u8(v1 + 0x3F, (u8)pp_ld_u16(fp + 0x3C));
            }
            {
                u32 base = pp_ld_u32(s0 + 0x2C);
                t1 = sp5C & 3;
                pp_st_u16(fp + 0x3E, (u16)t1);
                dma_pieces(fp, v1 + 0x24, ((sp5C & 0xFFFC) << 1) + base, ((sp44 + t1 + 3) & 0xFFFC) << 1,
                           base, v1, t4, t5);
                v1 = pp_ld_u32(fp + 0x40); t1 = pp_ld_u16(fp + 0x3E);
                t4 = pp_ld_u32(fp + 0x4C); t5 = pp_ld_u32(fp + 0x50);
            }
            goto L3498;
        } else if (fmt != 3) {
            t1 = pp_ld_u16(fp + 0x3E);
            q = pp_ld_u16(fp + 0x3C);
            goto L34AC;
        }
        if (sp58 == 0) {
            pp_st_u32(v1 + 0x30, 0);
            pp_st_u8(v1 + 0x3D, 0);
        } else {
            u32 base = pp_ld_u32(s0 + 0x2C);
            t0 = sp60 & 0x3F;
            t1 = t0 & 0x1F;
            pp_st_u32(fp + 0x2C, t1);
            pp_st_u16(fp + 0x3C, (u16)t0);
            dma_pieces(fp, v1 + 0x30, (sp60 >> 6) * 0x28u + base + 0x100,
                       ((((sp48 + t1 + 0x1F) >> 5) + (u32)((s32)t0 >> 5) + 1) >> 1) * 0x28u,
                       base + 0x100, v1, t4, t5);
            v1 = pp_ld_u32(fp + 0x40);
            t4 = pp_ld_u32(fp + 0x4C); t5 = pp_ld_u32(fp + 0x50);
            pp_st_u8(v1 + 0x3F, (u8)pp_ld_u16(fp + 0x3C));
            {
                u32 t6 = pp_ld_u32(fp + 0x2C);
                pp_st_u16(fp + 0x3C, (u16)t6);
                pp_st_u8(v1 + 0x3D, (u8)((pp_ld_u32(fp + 0x48) + t6 + 0x1F) >> 5));
            }
        }
        {
            u32 base = pp_ld_u32(s0 + 0x2C);
            t0 = sp5C & 0x3F;
            t2 = t0 & 0x1F;
            pp_st_u32(fp + 0x2C, t2);
            pp_st_u16(fp + 0x3E, (u16)t0);
            dma_pieces(fp, v1 + 0x24, (sp5C >> 6) * 0x28u + base + 0x100,
                       ((((sp44 + t2 + 0x1F) >> 5) + (u32)((s32)t0 >> 5) + 1) >> 1) * 0x28u,
                       base + 0x100, v1, t4, t5);
            v0 = pp_call_i(0x80012234u, "i", "hw_codebook_fetch", 1, pp_ai(pp_ld_u32(s0 + 0x2C)));
            v1 = pp_ld_u32(fp + 0x40); t1 = pp_ld_u16(fp + 0x3E); t2 = pp_ld_u32(fp + 0x2C);
            t4 = pp_ld_u32(fp + 0x4C); t5 = pp_ld_u32(fp + 0x50);
            pp_st_u32(v1 + 0x40, v0);
        }
        goto L33D8;
    } else {                                            /* sample already in RDRAM */
        u32 fmt = pp_ld_u8(s0 + 0x5D);
        if (fmt == 0) {
            if (sp58 == 0) {
                pp_st_u32(v1 + 0x30, 0);
                pp_st_u16(v1 + 0x42, 0);
            } else {
                pp_st_u16(fp + 0x3C, (u16)(sp60 & 3));
                pp_st_u32(v1 + 0x30, ((sp60 & 0xFFFC) << 1) + pp_ld_u32(s0 + 0x2C));
                pp_st_u16(v1 + 0x3A, 0);
                pp_st_u16(v1 + 0x38, (u16)(((pp_ld_u32(fp + 0x48) + pp_ld_u16(fp + 0x3C) + 3) & 0xFFFC) << 1));
                pp_st_u16(v1 + 0x42, (u16)pp_ld_u32(fp + 0x48));
                pp_st_u8(v1 + 0x3F, (u8)pp_ld_u16(fp + 0x3C));
            }
            pp_st_u32(v1 + 0x24, ((sp5C & 0xFFFC) << 1) + pp_ld_u32(s0 + 0x2C));
            t1 = sp5C & 3;
            pp_st_u16(v1 + 0x2E, 0);
            pp_st_u16(v1 + 0x2C, (u16)(((sp44 + t1 + 3) & 0xFFFC) << 1));
            goto L3498;
        } else if (fmt != 3) {
            t1 = pp_ld_u16(fp + 0x3E);
            q = pp_ld_u16(fp + 0x3C);
            goto L34AC;
        }
        if (sp58 == 0) {
            pp_st_u32(v1 + 0x30, 0);
            pp_st_u8(v1 + 0x3D, 0);
        } else {
            u32 a0b = sp60 & 0x3F;
            t1 = a0b & 0x1F;
            pp_st_u32(v1 + 0x30, (sp60 >> 6) * 0x28u + pp_ld_u32(s0 + 0x2C) + 0x100);
            pp_st_u16(v1 + 0x3A, 0);
            pp_st_u8(v1 + 0x3F, (u8)a0b);
            pp_st_u16(v1 + 0x38, (u16)(((((pp_ld_u32(fp + 0x48) + t1 + 0x1F) >> 5) + (u32)((s32)a0b / 32) + 1) >> 1) * 0x28u));
            pp_st_u8(v1 + 0x3D, (u8)((pp_ld_u32(fp + 0x48) + t1 + 0x1F) >> 5));
            pp_st_u16(fp + 0x3C, (u16)t1);
        }
        {
            t1 = sp5C & 0x3F;
            t2 = t1 & 0x1F;
            pp_st_u32(v1 + 0x24, (sp5C >> 6) * 0x28u + pp_ld_u32(s0 + 0x2C) + 0x100);
            pp_st_u16(v1 + 0x2E, 0);
            pp_st_u16(v1 + 0x2C, (u16)(((((sp44 + t2 + 0x1F) >> 5) + (u32)((s32)t1 / 32) + 1) >> 1) * 0x28u));
            pp_st_u32(v1 + 0x40, pp_ld_u32(s0 + 0x2C));
        }
    }
L33D8:
    q = pp_ld_u16(fp + 0x3C);
    pp_st_u8(v1 + 0x3E, (u8)t1);
    t1 = t2 & 0xFFFF;
    pp_st_u8(v1 + 0x3C, (u8)((sp44 + t1 + 0x1F) >> 5));
    goto L34AC;
L3498:
    pp_st_u8(v1 + 0x3C, 0);
    pp_st_u8(v1 + 0x3E, (u8)t1);
    pp_st_u16(v1 + 0x40, (u16)sp44);
    q = pp_ld_u16(fp + 0x3C);
L34AC:
    pp_st_u16(v1 + 0x4E, (u16)t5);
    if (t4 == (u32)-1) {
        pp_st_u16(v1 + 0x48, 0x4000);
    } else if (t4 == (u32)-2) {
        pp_st_u16(v1 + 0x48, (u16)(sp54 + t1));
        pp_st_u16(v1 + 0x4A, (u16)(sp54 + t1 - 0x20));
    } else {
        pp_st_u16(v1 + 0x48, (u16)(sp54 + t1));
        if (pp_ld_u32(v1 + 0x30) != 0)
            pp_st_u16(v1 + 0x4A, (u16)((q + t4) | 0x8000u));
        else
            pp_st_u16(v1 + 0x4A, (u16)(t1 + t4));
    }
    pp_st_u8(s0 + 0x60, (u8)a2);
    pp_st_u32(fp + 0x40, v1);
    pp_call_v(0x80011A64u, "iii", "hw_env_update", 3, pp_ai(s0), pp_ai(0xC0), pp_ai(fp + 0x6B));
    v1 = pp_ld_u32(fp + 0x40);
    if (pp_ld_u8(s0) == 1) {
        for (u32 k = 0; k < 4; k++) {
            s32 g = gain16(s0, k);
            pp_st_u16(s0 + 0x18 + 2 * k, (u16)g);
            pp_st_u32(v1 + 4 * k, (u32)g << 16);
        }
        pp_st_u32(v1 + 0x10, 0);
        pp_st_u32(v1 + 0x14, 0);
        pp_st_u32(v1 + 0x18, 0);
        pp_st_u32(v1 + 0x1C, 0);
    } else {
        for (u32 k = 0; k < 4; k++)
            pp_st_u32(v1 + 4 * k, (u32)(s32)pp_ld_s16(s0 + 0x18 + 2 * k) << 16);
        for (u32 k = 0; k < 4; k++) {
            s32 g = gain16(s0, k);
            pp_st_u16(s0 + 0x18 + 2 * k, (u16)g);
            pp_st_u32(v1 + 0x10 + 4 * k, (u32)pp_div_s32((s32)(((u32)g << 16) - pp_ld_u32(v1 + 4 * k)), 192));
        }
    }
    pp_st_u16(v1 + 0x22, pp_ld_u16(s0 + 4));
    pp_st_u32(fp + 0x40, v1);
    f0 = pp_call_d(0x8001E688u, "d", "f64_trunc_u32", 1, pp_ad(pp_ld_f64(s0 + 8)));
    v1 = pp_ld_u32(fp + 0x40);
    pp_st_u16(v1 + 0x20, (u16)pp_f2i_u32((pp_ld_f64(s0 + 8) - f0) * 65536.0));
    pp_st_u32(v1 + 0x44, 0);
    pp_st_u16(v1 + 0x4C, (u16)(pp_ld_u32(fp + 0x44) * ((u32)pp_ld_u16(s0 + 4) << 4) + pp_ld_u16(v1 + 0x20)));
    v0 = BLOCK();
    pp_st_u16(v0, (u16)(pp_ld_u16(v0) + 1));
    pp_call_v(0x80011D74u, "ii", "hw_voice_advance", 2, pp_ai(s0), pp_ai(0xC0));
    pp_st_u8(s0, pp_ld_u8(fp + 0x6B));
}

PPRet pp_thunk_hw_voice_build_sfd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_hw_voice_build_sfd(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_build_sfd = { "hw_voice_build_sfd", 0x80012D18u, "iii", 'v', 32, pp_thunk_hw_voice_build_sfd, 'o' };
