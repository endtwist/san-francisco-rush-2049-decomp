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
 * streamed samples (flag bit 0) and hw_codebook_fetch() for the codebook, or
 * pointing straight into RAM otherwise. It then steps the envelope with
 * hw_env_update(), converts the four voice gains into the record's start
 * values and per-frame steps (the steps are skipped for a voice that has
 * only just started), stores the pitch and sub-sample phase, bumps the
 * block's command count, advances the voice with hw_voice_advance() and
 * stores the resulting active state in the voice.
 *
 * ROM: 0x80012D18 (3148 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

#define BLOCK() (LD(g_hw.sfd_current) + (u32)pp_ld_u16(LD(g_hw.sfd_used_ptr)) * 0xA10u)

static void dma_pieces(u32 fp, u32 dst, u32 a1, u32 a2, u32 a3, u32 v1, u32 t4, u32 t5)
{
    pp_st_u32(fp + 0x50, t5);
    pp_st_u32(fp + 0x4C, t4);
    pp_st_u32(fp + 0x40, v1);
    hw_sample_cache_resolve(dst, a1, a2, a3);
}

/* trunc.w.s of (f32)(s16) x f32 -> s16 */
static s32 gain16(u32 s0, u32 k)
{
    f32 p = (f32)(s32)pp_ld_s16(s0 + 0x40 + 2 * k) * LDR(heap_8010FC80_3328, s0, value);
    return (s16)pp_f2i_s32(p);
}

void pp_hw_voice_build_sfd(u32 a0, u32 a1, u32 a2)
{
    PP_FRAME_ROM(fp, 0x78);
    const u32 s0 = a0;
    u32 v1, v0, n, t0, a3, t1 = 0, t2, t4, t5, sp54, sp58, sp5C, sp44, sp48 = 0, sp60 = 0, q;
    f64 f0;
    (void)a1;

    v0 = BLOCK();
    v1 = v0 + LDR(heap_8010FC80_7744, v0, counter) * 0x50u + 0x10;
    {
        u32 na = LD(g_hw.cmd_cursor) + 0x50;
        ST(g_hw.cmd_cursor, na);
        pp_st_u32(fp + 0x40, v1);
        pp_st_u32(0x80038034u, dcache_create_dirty_range(LD(g_hw.cmd_cursor_aligned), na));
    }
    n = ((LDR(heap_8010FC80_3328, s0, rate) * 192u + 0xFFFu) >> 12) + 6;
    pp_st_u32(fp + 0x74, n);
    f0 = f64_trunc_u32(LDR(heap_8010FC80_3328, s0, position));
    pp_st_u8(fp + 0x6B, 2);
    t0 = LDR(heap_8010FC80_3328, s0, loop_length);
    a3 = LDR(heap_8010FC80_3328, s0, loop_start) + LDR(heap_8010FC80_3328, s0, loop_length);
    t5 = 0;
    if (t0 != 0 && (LDR(heap_8010FC80_3328, s0, held) != 0 || LDR(heap_8010FC80_3328, s0, stop_loop) == 0) &&
        !(a3 < (v0 = pp_f2i_u32(f0)))) {
        if (!(a3 < v0 + n)) {
            sp5C = v0; sp54 = n - 6; sp58 = 0; t4 = (u32)-1;
        } else {
            u32 lp = LDR(heap_8010FC80_3328, s0, loop_start), a2w = n - a3 + v0;
            if (!(lp < v0)) {
                sp5C = v0; sp58 = 0;
                sp54 = LDR(heap_8010FC80_3328, s0, loop_start) - v0 + LDR(heap_8010FC80_3328, s0, loop_length);
                t5 = 0;
                t4 = LDR(heap_8010FC80_3328, s0, loop_start) - v0;
            } else if (t0 < a2w || !(a2w < v0 - lp)) {
                sp5C = lp;
                t5 = v0 - lp;
                sp58 = 0; t4 = 0;
                sp54 = LDR(heap_8010FC80_3328, s0, loop_length);
            } else {
                sp54 = a3 - v0; sp5C = v0;
                sp58 = a2w - 6; t4 = 0;
                sp60 = LDR(heap_8010FC80_3328, s0, loop_start);
                pp_st_u32(fp + 0x60, sp60);
            }
        }
    } else {
        t5 = 0; t4 = (u32)-1;
        v0 = pp_f2i_u32(f0);
        if (!(v0 + n < LDR(heap_8010FC80_3328, s0, length))) {
            sp5C = v0; t5 = 0; sp58 = 0;
            sp54 = LDR(heap_8010FC80_3328, s0, length) - v0 + 0x20;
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
        u32 fmt = LDR(heap_8010FC80_3328, s0, format);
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
            v0 = hw_codebook_fetch(pp_ld_u32(s0 + 0x2C));
            v1 = pp_ld_u32(fp + 0x40); t1 = pp_ld_u16(fp + 0x3E); t2 = pp_ld_u32(fp + 0x2C);
            t4 = pp_ld_u32(fp + 0x4C); t5 = pp_ld_u32(fp + 0x50);
            pp_st_u32(v1 + 0x40, v0);
        }
        goto L33D8;
    } else {                                            /* sample already in RDRAM */
        u32 fmt = LDR(heap_8010FC80_3328, s0, format);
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
    hw_env_update(s0, 0xC0, fp + 0x6B);
    v1 = pp_ld_u32(fp + 0x40);
    if (LDR(heap_8010FC80_3328, s0, active) == 1) {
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
    pp_st_u16(v1 + 0x22, LDR(heap_8010FC80_3328, s0, rate));
    pp_st_u32(fp + 0x40, v1);
    f0 = f64_trunc_u32(LDR(heap_8010FC80_3328, s0, position));
    v1 = pp_ld_u32(fp + 0x40);
    pp_st_u16(v1 + 0x20, (u16)pp_f2i_u32((LDR(heap_8010FC80_3328, s0, position) - f0) * 65536.0));
    pp_st_u32(v1 + 0x44, 0);
    pp_st_u16(v1 + 0x4C, (u16)(pp_ld_u32(fp + 0x44) * ((u32)LDR(heap_8010FC80_3328, s0, rate) << 4) + pp_ld_u16(v1 + 0x20)));
    v0 = BLOCK();
    STR(heap_8010FC80_7744, v0, counter, (u16)(LDR(heap_8010FC80_7744, v0, counter) + 1));
    hw_voice_advance(s0, 0xC0);
    STR(heap_8010FC80_3328, s0, active, pp_ld_u8(fp + 0x6B));
}

PPRet pp_thunk_hw_voice_build_sfd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_hw_voice_build_sfd(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_build_sfd = { "hw_voice_build_sfd", 0x80012D18u, "iii", 'v', 32, pp_thunk_hw_voice_build_sfd, 'o' };
