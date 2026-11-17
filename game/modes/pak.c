/*
 * pak — controller pak layer: error mapping, name encoding and the dirty-block cache.
 *
 * pak_err_map (ROM 0x800A1E94) maps a libultra PFS error number to the game's status code.
 * pak_str_encode (0x800A150C) converts a game string, one-byte or 16-bit (first byte
 * 255), to the pak character set through the table at 0x8011EAEC, padding with zeros
 * to the requested length. pak_dirty_mark (0x800A1DD4) sets or clears the dirty
 * bits of a block range and pak_dirty_next (0x800A1C6C) finds the next dirty run.
 * Each open note keeps a RAM image of the file followed by a dirty bitmap with one
 * bit per 32-byte block. Writes mark blocks dirty, and the flush repeatedly asks
 * for the first dirty run, writes it with osPfsReadWriteFile and clears it.
 * The file also has the host helpers that read a libultra PFS image.
 *
 * ROM: 0x800A1E94 (132 bytes)  pak_err_map
 * ROM: 0x800A150C (312 bytes)  pak_str_encode
 * ROM: 0x800A1DD4 (192 bytes)  pak_dirty_mark
 * ROM: 0x800A1C6C (360 bytes)  pak_dirty_next
 */
#include <stdio.h>
#include <stdlib.h>
#include "pak.h"

s32 pak_err_map(s32 e)
{
    /* jump table 0x80123B68; PFS_ERR_* numbering from libultra os_pfs.h */
    static const s32 map[12] = { 0, 2, 3, 4, 5, 7, 9, 6, 6, 8, 10, 10 };
    return (u32)e < 12u ? map[e] : 15;
}

static int pak_char_lookup(u16 code, u8* out)
{
    u32 i;
    for (i = 0; i < 0x100; i++)
        if (gc_r16(PAK_CHARTAB_ADDR + 2u * i) == code) { *out = (u8)i; return 1; }
    return 0;
}

void pak_str_encode(u32 dst, u32 src, s32 n)
{
    const u32 lim = (u32)n & 0xFFu;   /* andi t1,a2,0xff */
    u32 count = 0, v1 = src;
    u8 code;
    if (gc_r8(src) == 0xFF) {         /* 16-bit (two-byte) character string */
        v1 = src + 1;
        if (!(gc_r8(v1) == 0 && gc_r8(v1 + 1) == 0)) {
            for (;;) {
                u16 c = (u16)((gc_r8(v1) << 8) | gc_r8(v1 + 1));
                v1 += 2;
                if (pak_char_lookup(c, &code)) { gc_w8(dst++, code); count++; }
                if (count == lim) break;
                if (gc_r8(v1) == 0 && gc_r8(v1 + 1) == 0) break;
            }
        }
    } else if (gc_r8(src) != 0) {
        for (;;) {
            if (pak_char_lookup(gc_r8(v1), &code)) { gc_w8(dst++, code); count++; }
            if (count == lim) break;
            v1++;
            if (gc_r8(v1) == 0) break;
        }
    }
    while ((s32)count < (s32)lim) { gc_w8(dst++, 0); count++; }  /* slt: signed */
}

void pak_dirty_mark(u32 handle, u32 addr, u32 len, s32 set)
{
    /* handle -> obj; obj+0x48 -> {u32 buf}; obj+0x40 = file size; bitmap at buf+size.
     * The ROM compares addr against [buf, buf+size) but every path computes
     * the same values, so no clamping actually happens. */
    const u32 obj = gc_r32(handle);
    const u32 buf = gc_r32(gc_r32(obj + 0x48));
    const u32 bitmap = buf + gc_r32(obj + 0x40);
    u32 first = (addr - buf) >> 5;
    const u32 last = (addr + len - buf - 1u) >> 5;
    if (last < first) return;
    for (; first <= last; first++) {
        const u32 b = bitmap + (first >> 3);
        const u8 bit = (u8)(1u << (first & 7u));
        gc_w8(b, set ? (u8)(gc_r8(b) | bit) : (u8)(gc_r8(b) & (u8)~bit));
        if (first == 0xFFFFFFFFu) break;
    }
}

s32 pak_dirty_next(u32 handle, u32 len_out, u32 off_out, u32 ptr_out)
{
    const u32 obj = gc_r32(handle);
    u32 buf, bitmap, slot, byte, blocks;
    int found = 0;
    if (gc_r32(obj + 0x48) == 0) return 0;
    gc_w32(len_out, 0);
    buf = gc_r32(gc_r32(obj + 0x48));
    bitmap = buf + gc_r32(obj + 0x40);
    slot = PAK_STATE_BASE + gc_r8(obj + 0x10) * PAK_STATE_STRIDE + gc_r8(obj + 0x11) * PAK_SLOT_STRIDE;
    for (byte = 0; byte < gc_r16(slot + 0x88) && !found; byte++) {
        const u8 bits = gc_r8(bitmap + byte);
        u32 bit;
        if (bits == 0) continue;      /* NOTE: an all-clean byte does NOT end a run */
        for (bit = 0; bit < 8; bit++) {
            const u32 run = gc_r32(len_out);
            if (bits & (1u << bit)) {
                if (run == 0) {
                    const u32 off = ((byte << 3) + bit) << 5;
                    gc_w32(off_out, off);
                    gc_w32(ptr_out, off + buf);
                    gc_w32(len_out, 1);
                } else {
                    gc_w32(len_out, run + 1);
                }
            } else if (run != 0) {
                found = 1;
                break;
            }
        }
    }
    blocks = gc_r32(len_out) << 5;     /* blocks -> bytes */
    gc_w32(len_out, blocks);
    return blocks != 0;
}

/* ---------------- host PFS image reader ---------------- */
int pak_pfs_list(const u8* pak, PakDirEntry* out, int max)
{
    int i, n = 0;
    for (i = 0; i < 16 && n < max; i++) {
        const u8* d = pak + 0x300 + i * 32;
        PakDirEntry* e = &out[n];
        u16 p;
        e->game_code = gc_be32(d);
        e->company_code = gc_be16(d + 4);
        if (e->game_code == 0 && e->company_code == 0) continue;
        e->slot = i;
        e->start_page = gc_be16(d + 6);
        e->status = d[8];
        e->data_sum = gc_be16(d + 10);
        memcpy(e->ext_name, d + 12, 4);
        memcpy(e->game_name, d + 16, 16);
        e->npages = 0;
        p = e->start_page;
        while (p != 1 && p != 3) {          /* 1 = end of chain, 3 = free */
            if (p < 5 || p >= 128 || e->npages >= 128) return -1;
            e->pages[e->npages++] = (u8)p;
            p = gc_be16(pak + 0x100 + p * 2);
        }
        n++;
    }
    return n;
}

long pak_pfs_read(const u8* pak, const PakDirEntry* e, u8* dst, long cap)
{
    long n = 0; int i;
    for (i = 0; i < e->npages; i++) {
        if (n + 256 > cap) return -1;
        memcpy(dst + n, pak + e->pages[i] * 256, 256); n += 256;
    }
    return n;
}

void pak_encode_host(const char* s, u8* dst, int n)
{
    int i = 0; u8 c;
    for (; *s && i < n; s++) if (pak_char_lookup((u8)*s, &c)) dst[i++] = c;
    for (; i < n; i++) dst[i] = 0;
}
