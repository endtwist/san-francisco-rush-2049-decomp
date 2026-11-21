/*
 * pak_note_check_repair (hand port, moved out of fe10_ptpak.c).
 *
 * ROM: 0x800C7818 (1704 bytes)
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

/* ---- 0x800C7818 draw_speedometer = the settings note check / repair  ----------------
 * ("draw_speedometer" is a historical name: the code draws nothing.) Implicit interface (IPA, callers 0x800C7FB8 /
 * 0x800C7FE4 / 0x800CCF8C / 0x800CCFA0): h = the note handle in fp, repair = the caller's outgoing word sp+4 (this
 * frame's sp+0x24); frame 0x20, s0..s7 are used without saving them (no caller reads them). Note object o = *h, its
 * image s7 = **(o + 0x2C), its pak handle *(o + 8). Returns 1 when a block of the image is found bad, else 0:
 *  - version byte s7+0xC != 0x10: repair -> delete the note (0x800A2680 (*(o + 8))) and return 0; else bad;
 *  - each block's stored checksum against 0x800B466C (data, length); a bad block, with repair: header (+0 over +4,
 *    0x18) re-summed and written (0x800A2504 (pak handle, block, length)); +0x1C (+0x20, 0x15) the 21 option bytes
 *    reset to the defaults 0x80146108 through the setter 0x800B4818 (h, i, value) (it writes them itself); +0x38 (+0x3C,
 *    0xB) 0x800C77C4 (o + 0x21) fills the default 10 bytes, o+0x2B = 1, bcopy 0x80007C68 (+0x3C, o + 0x21, 0xB), re-summed,
 *    written (0xF); +0x48 / +0x5C / +0x6C / +0x80 (+4, 0x10 / 0xC / 0x10 / 8): the setter for options 0x15..0x28 from
 *    0x8014611D with the byte 0x8014978C = 0 / 6 / 0xE / 0x12 around it (restored after), the block cleared (0x80002790)
 *    and written (0x14 / 0x10 / 0x14 / 0xC); then the record tables +0x8C (6 x 0x60), +0x50C (4 x 0x40), +0x60C
 *    (8 x 0xC), +0x66C (1 x 0x18), +0x684 (4 x 0x1C), +0x6F4 (1 x 0x4C): each entry's word 0 against the sum of the
 *    entry's next (size - 4) bytes, a bad entry cleared and written; +0x740 (13 x 0x10, sums of 0xC): a bad entry is
 *    rebuilt by 0x800C760C (implicit s1 = h, s2 = the entry index) and written (0x10). */
static void dsp_write(u32 h, u32 blk, u32 n)
{
    pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(h) + 8), blk, n);
}

static void dsp_reset_opts(u32 h, u32 k, u32 blk, u32 n)
{
    s8 s3 = LD(g_track_index);
    pp_st_u8(0x8014978Cu, (u8)k);
    u32 s1 = 0x8014611Du;
    for (u32 i = 0x15; i != 0x29; i++, s1++)
        profile_option_set(h, i & 0xFF, (s32)pp_ld_s8(s1));
    pp_st_u8(0x8014978Cu, (u8)s3);
    rom_memset(blk, 0, n);
    dsp_write(h, blk, n);
}

static u32 dsp_sum(u32 p, u32 n)
{
    return pak_block_checksum(p, n);
}

static u32 dsp_table(u32 h, u32 rep, u32 s7, u32 off, u32 stride, u32 lim)
{
    u32 bad = 0;
    for (u32 i = 0; i < lim; i += stride) {
        u32 e = s7 + off + i;
        u32 v = dsp_sum(e + 4, stride - 4);
        if (v != pp_ld_u32(e)) {
            bad = 1;
            if (rep != 0) {
                rom_memset(e, 0, stride);
                dsp_write(h, e, stride);
            }
        }
    }
    return bad;
}

u32 draw_speedometer_port(u32 h, u32 rep)
{
    PP_FRAME_ROM(sp, 0x20);
    u32 res = 0;
    u32 o = pp_ld_u32(h);
    u32 s7 = pp_ld_u32(pp_ld_u32(o + 0x2C));
    if (pp_ld_u8(s7 + 0xC) != 0x10) {
        if (rep != 0) {
            pak_note_delete(pp_ld_u32(o + 8));
            return 0;
        }
        res = 1;
    }
    u32 v = dsp_sum(s7 + 4, 0x18);
    if (v != pp_ld_u32(s7)) {
        res = 1;
        if (rep != 0) {
            pp_st_u32(s7, dsp_sum(s7 + 4, 0x18));
            dsp_write(h, s7, 4);
        }
    }
    v = dsp_sum(s7 + 0x20, 0x15);
    if (v != pp_ld_u32(s7 + 0x1C)) {
        res = 1;
        if (rep != 0) {
            for (u32 i = 0; i != 0x15; i++)
                profile_option_set(h, i & 0xFF, (s32)pp_ld_s8(0x80146108u + i));
        }
    }
    v = dsp_sum(s7 + 0x3C, 0xB);
    if (v != pp_ld_u32(s7 + 0x38)) {
        res = 1;
        if (rep != 0) {
            profile_controls_default(pp_ld_u32(h) + 0x21);
            pp_st_u8(pp_ld_u32(h) + 0x2B, 1);
            rom_memcpy(s7 + 0x3C, pp_ld_u32(h) + 0x21, 0xB);
            pp_st_u32(s7 + 0x38, dsp_sum(s7 + 0x3C, 0xB));
            dsp_write(h, s7 + 0x38, 0xF);
        }
    }
    static const u32 OPT[4][4] = { { 0x48, 0x10, 0, 0x14 }, { 0x5C, 0xC, 6, 0x10 }, { 0x6C, 0x10, 0xE, 0x14 }, { 0x80, 8, 0x12, 0xC } };
    for (int b = 0; b < 4; b++) {
        u32 blk = s7 + OPT[b][0];
        v = dsp_sum(blk + 4, OPT[b][1]);
        if (v != pp_ld_u32(blk)) {
            res = 1;
            if (rep != 0) dsp_reset_opts(h, OPT[b][2], blk, OPT[b][3]);
        }
    }
    res |= dsp_table(h, rep, s7, 0x8C, 0x60, 0x240);
    res |= dsp_table(h, rep, s7, 0x50C, 0x40, 0x100);
    res |= dsp_table(h, rep, s7, 0x60C, 0xC, 0x60);
    res |= dsp_table(h, rep, s7, 0x66C, 0x18, 0x18);
    res |= dsp_table(h, rep, s7, 0x684, 0x1C, 0x70);
    res |= dsp_table(h, rep, s7, 0x6F4, 0x4C, 0x4C);
    for (u32 i = 0; i != 0xD; i++) {
        u32 e = s7 + 0x740 + (i << 4);
        v = dsp_sum(e + 4, 0xC);
        if (v != pp_ld_u32(e)) {
            res = 1;
            if (rep != 0) {
                profile_car_parts_default_set(h, i);
                dsp_write(h, e, 0x10);
            }
        }
    }
    (void)sp;
    return res;
}


static PPRet t_dsp(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = draw_speedometer_port(a[0].v.i, a[1].v.i); return r; }
const PPPortInfo pp_info_pak_note_check_repair = { "pak_note_check_repair", 0x800C7818u, "ii", 'i', 32, t_dsp, 'h' };
