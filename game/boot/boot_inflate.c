/* game/boot/boot_inflate.c — the ROM's DEFLATE decoder (static image 0x80004D50..0x800069FC), hand-ported
 * 1:1 from the disassembly (docs/119). It is the classic gzip 1.2.4 inflate.c (Mark Adler) built by IDO with three
 * N64 changes: the bit buffer is filled 16 bits at a time (two input bytes, low byte first), the Huffman tables come
 * from a bump allocator over one caller-supplied block (no free: the pool is reset), and the output is written
 * straight to memory (no sliding window: back references read the output itself).
 *
 *   0x80004D50 huft_pool_init(base, size)        pool base / size, used = 0
 *   0x80004D6C huft_alloc(n)                      used += n; return base + used - n  (no bound check)
 *   0x80004D98 huft_build(b, n, s, d, e, t, m)    gzip huft_build (BMAX 16, N_MAX 288; v[] from the pool)
 *   0x80005464 inflate_codes(tl, td, bl, bd)
 *   0x8000595C inflate_stored()
 *   0x80005B7C inflate_fixed()
 *   0x80005D44 inflate_dynamic()
 *   0x800064D4 inflate_block(int *e)
 *   0x80006678 inflate_loop()                     returns 1 on a bad block, else 0 after the last block
 *   0x800066D4 inflate_refill()                   input exhausted: wait for the pending cartridge DMA, swap the two
 *                                                 4 KB buffers, start the next DMA, return the first 16-bit word
 *   0x8000697C inflate_ram(src, len, dst)         RAM source (the saved-ghost / text loader 0x800CBE08)
 * The cartridge entry 0x80006814 is a host endpoint (boot_spine.c bsp_inflate_rom: decoded resources).
 *
 * The names in levels.tsv come from an older guess: 0x80004D50 "inflate_flush_window" is the pool init,
 * 0x80005464 "inflate_free_window" is inflate_codes, 0x800066D4 "inflate_read_bits" is the refill and 0x8000697C
 * "inflate_entry_alt" the RAM entry.
 *
 * Globals (RDRAM): input pointer / end 0x800354B0 / B4, output pointer 0x800354B8, bit buffer 0x800354BC, bit count
 * 0x800354C0, pool base / used / size 0x800354C4 / C8 / CC, cartridge address 0x800354D0, buffer toggle 0x800354D4,
 * PI message block 0x800354D8, DMA queue 0x80035428, input buffers 0x80084A50 / 0x80085A50. The DEFLATE tables are
 * game data read from the mirror: border[] (u32) 0x8002B040, cplens / cplext / cpdist / cpdext (u16) 0x8002B08C /
 * 0x8002B0CC / 0x8002B10C / 0x8002B148, mask_bits[] (u16) 0x8002B184, lbits / dbits 0x8002B1A8 / 0x8002B1AC.
 *
 * Every memory-resident local lives in a ROM-exact frame (PP_FRAME_ROM) at the ROM's sp offsets: huft_build's
 * struct huft r is copied whole (8 bytes) into the tables, so its two padding bytes and the unused half of v carry
 * whatever the frame slot held, exactly as on the console. Shifts by a register (sllv / srlv) use the low 5 bits. */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define G_INPTR   0x800354B0u
#define G_INEND   0x800354B4u
#define G_OUTPTR  0x800354B8u
#define G_BITBUF  0x800354BCu
#define G_BITCNT  0x800354C0u
#define G_POOL    0x800354C4u
#define G_USED    0x800354C8u
#define G_PSIZE   0x800354CCu
#define G_SRC     0x800354D0u
#define G_TOGGLE  0x800354D4u
#define G_PIMB    0x800354D8u
#define G_MQ      0x80035428u
#define BUF_A     0x80084A50u
#define BUF_B     0x80085A50u
#define T_BORDER  0x8002B040u
#define T_CPLENS  0x8002B08Cu
#define T_CPLEXT  0x8002B0CCu
#define T_CPDIST  0x8002B10Cu
#define T_CPDEXT  0x8002B148u
#define T_MASK    0x8002B184u
#define T_LBITS   0x8002B1A8u
#define T_DBITS   0x8002B1ACu

/* the inlined NEXTBYTE pair of every NEEDBITS: two input bytes while the input lasts, else the refill */
static u32 bi_word(void)
{
    u32 p = pp_ld_u32(G_INPTR);
    if (p < pp_ld_u32(G_INEND)) {
        pp_st_u32(G_INPTR, p + 2);
        p = pp_ld_u32(G_INPTR);
        return (u32)pp_ld_u8(p - 1) << 8 | pp_ld_u8(p - 2);
    }
    return CI(0x800066D4u, "", "inflate_refill", 0);
}

#define SH(v, n) ((u32)(v) << ((n) & 31))
#define SR(v, n) ((u32)(v) >> ((n) & 31))

/* NEEDBITS(n): the ROM inlines it at every site (sltu k < n; or with the 16-bit word shifted by k; k += 16) */
static void bi_need(u32 *b, u32 *k, u32 n)
{
    while (*k < n) {
        *b |= SH(bi_word(), *k);
        *k += 16;
    }
}
#define NEEDBITS(n) bi_need(&b, &k, (u32)(n));

/* 0x80004D50 */
void bi_huft_pool_init(u32 base, u32 size)
{
    pp_st_u32(G_POOL, base);
    pp_st_u32(G_PSIZE, size);
    pp_st_u32(G_USED, 0);
}

/* 0x80004D6C */
u32 bi_huft_alloc(u32 n)
{
    pp_st_u32(G_USED, pp_ld_u32(G_USED) + n);
    return pp_ld_u32(G_USED) - n + pp_ld_u32(G_POOL);
}

/* 0x80004D98 huft_build(b, n, s, d, e, t, m): frame 0x170; c[17] sp+0x128, x[17] sp+0x70, u[16] sp+0xBC,
 * r sp+0xFC (e, b, 2 pad, v), spills: &c[k] 0x50, y 0x68, v 0xB8, p 0x108, g 0x120, a 0x16C; the caller's
 * home slots n 0x174, s 0x178, d 0x17C, t 0x184 */
s32 bi_huft_build(u32 bp, u32 n, u32 s, u32 d, u32 e, u32 t, u32 m)
{
    PP_FRAME_ROM(fp, 0x170);
    u32 c = fp + 0x128, x = fp + 0x70, u = fp + 0xBC, r = fp + 0xFC;
    u32 i, j, f, a, z, p, q, v, xp, mask, jb;
    s32 k, g, h, l, w, y;
    pp_st_u32(fp + 0x178, s);
    pp_st_u32(fp + 0x17C, d);
    CV(0x80002790u, "iii", "memset", 3, A(c), A(0), A(0x44));
    p = bp;
    i = n;
    do {
        pp_st_u32(c + 4 * pp_ld_u32(p), pp_ld_u32(c + 4 * pp_ld_u32(p)) + 1);
        p += 4;
    } while (--i);
    if (pp_ld_u32(c) == n) {
        pp_st_u32(t, 0);
        pp_st_u32(m, 0);
        return 0;
    }
    l = (s32)pp_ld_u32(m);
    for (j = 1; j != 17; j++)
        if (pp_ld_u32(c + 4 * j) != 0) break;
    k = (s32)j;
    if ((u32)l < j) l = (s32)j;
    for (i = 16; i != 0; i--)
        if (pp_ld_u32(c + 4 * i) != 0) break;
    g = (s32)i;
    if (i < (u32)l) l = (s32)i;
    pp_st_u32(m, (u32)l);
    for (y = (s32)SH(1, j); j < i; j++, y = (s32)((u32)y << 1)) {
        y -= (s32)pp_ld_u32(c + 4 * j);
        if (y < 0) return 2;
    }
    y -= (s32)pp_ld_u32(c + 4 * i);
    if (y < 0) return 2;
    pp_st_u32(c + 4 * i, pp_ld_u32(c + 4 * i) + (u32)y);
    pp_st_u32(fp + 0x174, n);
    pp_st_u32(x + 4, 0);
    j = 0;
    p = c + 4;
    xp = x + 8;
    while (--i) {
        j += pp_ld_u32(p);
        p += 4;
        pp_st_u32(xp, j);
        xp += 4;
    }
    pp_st_u32(fp + 0x120, (u32)g);
    v = CI(0x80004D6Cu, "i", "huft_alloc", 1, A(0x480));
    pp_st_u32(fp + 0xB8, v);
    p = bp;
    i = 0;
    do {
        pp_st_u32(fp + 0x68, (u32)y);
        j = pp_ld_u32(p);
        p += 4;
        if (j != 0) {
            pp_st_u32(v + 4 * pp_ld_u32(x + 4 * j), i);
            pp_st_u32(x + 4 * j, pp_ld_u32(x + 4 * j) + 1);
        }
    } while (++i < n);
    i = 0;
    pp_st_u32(x, 0);
    p = v;
    h = -1;
    w = -l;
    pp_st_u32(u, 0);
    q = 0;
    z = 0;
    for (; k <= g; k++) {
        pp_st_u32(fp + 0x50, c + 4 * (u32)k);
        a = pp_ld_u32(c + 4 * (u32)k);
        while (a--) {
            while (k > w + l) {
                h++;
                w += l;
                z = (u32)(g - w);
                if ((u32)l < z) z = (u32)l;
                j = (u32)(k - w);
                f = SH(1, j);
                if (a + 1 < f) {
                    f -= a + 1;
                    xp = c + 4 * (u32)k;
                    while (++j < z) {
                        xp += 4;
                        f <<= 1;
                        if (!(pp_ld_u32(xp) < f)) break;
                        f -= pp_ld_u32(xp);
                    }
                }
                z = SH(1, j);
                pp_st_u32(fp + 0x16C, a);
                pp_st_u32(fp + 0x108, p);
                q = CI(0x80004D6Cu, "i", "huft_alloc", 1, A(z * 8 + 8));
                if (q == 0) return 3;
                pp_st_u32(t, q + 8);
                t = q + 4;
                pp_st_u32(t, 0);
                q += 8;
                pp_st_u32(u + 4 * (u32)h, q);
                if (h != 0) {
                    pp_st_u32(x + 4 * (u32)h, i);
                    pp_st_u8(r, (u8)(j + 16));
                    pp_st_u32(r + 4, q);
                    pp_st_u8(r + 1, (u8)l);
                    jb = pp_ld_u32(u + 4 * (u32)h - 4) + 8 * SR(i, w - l);
                    pp_st_u32(jb, pp_ld_u32(r));
                    pp_st_u32(jb + 4, pp_ld_u32(r + 4));
                }
            }
            mask = SH(1, w) - 1;
            pp_st_u8(r + 1, (u8)(k - w));
            if (!(p < pp_ld_u32(fp + 0x174) * 4 + pp_ld_u32(fp + 0xB8))) {
                pp_st_u8(r, 99);
            } else if (pp_ld_u32(p) < s) {
                if (pp_ld_u32(p) < 256) pp_st_u8(r, 16);
                else pp_st_u8(r, 15);
                pp_st_u16(r + 4, (u16)pp_ld_u32(p));
                p += 4;
            } else {
                pp_st_u8(r, (u8)pp_ld_u16(e + pp_ld_u32(p) * 2 - s * 2));
                pp_st_u16(r + 4, pp_ld_u16(d + pp_ld_u32(p) * 2 - s * 2));
                p += 4;
            }
            f = SH(1, k - w);
            for (j = SR(i, w); j < z; j += f) {
                pp_st_u32(q + 8 * j, pp_ld_u32(r));
                pp_st_u32(q + 8 * j + 4, pp_ld_u32(r + 4));
            }
            for (j = SH(1, k + 31); i & j; j >>= 1) i ^= j;
            i ^= j;
            while ((i & mask) != pp_ld_u32(x + 4 * (u32)h)) {
                w -= l;
                mask = SH(1, w) - 1;
                h--;
            }
        }
    }
    pp_st_u32(fp + 0x184, t);
    y = (s32)pp_ld_u32(fp + 0x68);
    return y != 0 && g != 1;
}

/* 0x80005464 inflate_codes(tl, td, bl, bd): frame 0x60; ml sp+0x48, md sp+0x44 */
s32 bi_inflate_codes(u32 tl, u32 td, u32 bl, u32 bd)
{
    PP_FRAME_ROM(fp, 0x60);
    u32 b, k, e, n, tp;
    s32 dd;
    pp_st_u32(fp + 0x60, tl);
    pp_st_u32(fp + 0x64, td);
    pp_st_u32(fp + 0x68, bl);
    pp_st_u32(fp + 0x6C, bd);
    pp_st_u32(fp + 0x44, pp_ld_u16(T_MASK + bd * 2));
    pp_st_u32(fp + 0x48, pp_ld_u16(T_MASK + bl * 2));
    b = pp_ld_u32(G_BITBUF);
    k = pp_ld_u32(G_BITCNT);
    for (;;) {
        NEEDBITS(bl)
        tp = (b & pp_ld_u32(fp + 0x48)) * 8 + tl;
        e = pp_ld_u8(tp);
        while (e > 16) {
            if (e == 99) return 1;
            b = SR(b, pp_ld_u8(tp + 1));
            k -= pp_ld_u8(tp + 1);
            e -= 16;
            NEEDBITS(e)
            tp = (pp_ld_u16(T_MASK + e * 2) & b) * 8 + pp_ld_u32(tp + 4);
            e = pp_ld_u8(tp);
        }
        b = SR(b, pp_ld_u8(tp + 1));
        k -= pp_ld_u8(tp + 1);
        if (e == 16) {
            pp_st_u8(pp_ld_u32(G_OUTPTR), (u8)pp_ld_u16(tp + 4));
            pp_st_u32(G_OUTPTR, pp_ld_u32(G_OUTPTR) + 1);
            continue;
        }
        if (e == 15) {
            pp_st_u32(G_BITBUF, b);
            pp_st_u32(G_BITCNT, k);
            return 0;
        }
        NEEDBITS(e)
        n = (pp_ld_u16(T_MASK + e * 2) & b) + pp_ld_u16(tp + 4);
        k -= e;
        b = SR(b, e);
        NEEDBITS(bd)
        tp = (b & pp_ld_u32(fp + 0x44)) * 8 + td;
        e = pp_ld_u8(tp);
        while (e > 16) {
            if (e == 99) return 1;
            b = SR(b, pp_ld_u8(tp + 1));
            k -= pp_ld_u8(tp + 1);
            e -= 16;
            NEEDBITS(e)
            tp = (pp_ld_u16(T_MASK + e * 2) & b) * 8 + pp_ld_u32(tp + 4);
            e = pp_ld_u8(tp);
        }
        b = SR(b, pp_ld_u8(tp + 1));
        k -= pp_ld_u8(tp + 1);
        NEEDBITS(e)
        dd = -pp_ld_u16(tp + 4) - (s32)(pp_ld_u16(T_MASK + e * 2) & b);
        k -= e;
        b = SR(b, e);
        if (dd < -8) {
            CI(0x80007C68u, "iii", "memcpy", 3, A(pp_ld_u32(G_OUTPTR)), A(pp_ld_u32(G_OUTPTR) + (u32)dd), A(n));
            pp_st_u32(G_OUTPTR, pp_ld_u32(G_OUTPTR) + n);
        } else {
            while (n--) {
                u32 o = pp_ld_u32(G_OUTPTR);
                pp_st_u8(o, pp_ld_u8(o + (u32)dd));
                pp_st_u32(G_OUTPTR, pp_ld_u32(G_OUTPTR) + 1);
            }
        }
    }
}

/* 0x8000595C */
s32 bi_inflate_stored(void)
{
    PP_FRAME_ROM(fp, 0x30);
    u32 k = pp_ld_u32(G_BITCNT), b = pp_ld_u32(G_BITBUF), n;
    (void)fp;
    n = k & 7;
    k -= n;
    b = SR(b, n);
    NEEDBITS(16)
    k -= 16;
    n = b & 0xFFFF;
    b >>= 16;
    NEEDBITS(16)
    if (n != (~b & 0xFFFF)) return 1;
    b >>= 16;
    k -= 16;
    while (n--) {
        NEEDBITS(8)
        pp_st_u8(pp_ld_u32(G_OUTPTR), (u8)b);
        b >>= 8;
        pp_st_u32(G_OUTPTR, pp_ld_u32(G_OUTPTR) + 1);
        k -= 8;
    }
    pp_st_u32(G_BITBUF, b);
    pp_st_u32(G_BITCNT, k);
    return 0;
}

/* 0x80005B7C inflate_fixed: frame 0x48; l sp+0x30, bd 0x34, bl 0x38, td 0x3C, tl 0x40 */
s32 bi_inflate_fixed(void)
{
    PP_FRAME_ROM(fp, 0x48);
    u32 l, i;
    s32 r;
    l = CI(0x80004D6Cu, "i", "huft_alloc", 1, A(0x480));
    pp_st_u32(fp + 0x30, l);
    for (i = 0; i < 144; i++) pp_st_u32(l + 4 * i, 8);
    for (; i < 256; i++) pp_st_u32(l + 4 * i, 9);
    for (; i < 280; i++) pp_st_u32(l + 4 * i, 7);
    for (; i < 288; i++) pp_st_u32(l + 4 * i, 8);
    pp_st_u32(fp + 0x38, 7);
    r = (s32)CI(0x80004D98u, "iiiiiii", "huft_build", 7, A(pp_ld_u32(fp + 0x30)), A(288), A(257), A(T_CPLENS),
                A(T_CPLEXT), A(fp + 0x40), A(fp + 0x38));
    if (r != 0) {
        pp_st_u32(G_USED, 0);
        return r;
    }
    l = pp_ld_u32(fp + 0x30);
    for (i = 0; i < 30; i++) pp_st_u32(l + 4 * i, 5);
    pp_st_u32(fp + 0x34, 5);
    r = (s32)CI(0x80004D98u, "iiiiiii", "huft_build", 7, A(pp_ld_u32(fp + 0x30)), A(30), A(0), A(T_CPDIST),
                A(T_CPDEXT), A(fp + 0x3C), A(fp + 0x34));
    if (r > 1) {
        pp_st_u32(G_USED, 0);
        return r;
    }
    r = (s32)CI(0x80005464u, "iiii", "inflate_codes", 4, A(pp_ld_u32(fp + 0x40)), A(pp_ld_u32(fp + 0x3C)),
                A(pp_ld_u32(fp + 0x38)), A(pp_ld_u32(fp + 0x34)));
    if (r != 0) return r < 0 ? r : 1;
    pp_st_u32(G_USED, 0);
    return 0;
}

/* 0x80005D44 inflate_dynamic: frame 0x98; nd sp+0x68, nl 0x6C, bd 0x74, bl 0x78, td 0x7C, tl 0x80, n 0x84,
 * m 0x88; ll[316] from the pool (at pool offset 0: the bit-length tables are freed by used = 0x4F0) */
s32 bi_inflate_dynamic(void)
{
    PP_FRAME_ROM(fp, 0x98);
    u32 ll, b, k, nb, j, i, l, n, td, bt;
    s32 r;
    ll = CI(0x80004D6Cu, "i", "huft_alloc", 1, A(0x4F0));
    k = pp_ld_u32(G_BITCNT);
    b = pp_ld_u32(G_BITBUF);
    NEEDBITS(5)
    k -= 5;
    pp_st_u32(fp + 0x6C, (b & 0x1F) + 257);
    b >>= 5;
    NEEDBITS(5)
    k -= 5;
    pp_st_u32(fp + 0x68, (b & 0x1F) + 1);
    b >>= 5;
    NEEDBITS(4)
    nb = (b & 0xF) + 4;
    b >>= 4;
    k -= 4;
    if (!(pp_ld_u32(fp + 0x6C) < 287) || !(pp_ld_u32(fp + 0x68) < 31)) return 1;
    j = 0;
    if (nb != 0) {
        bt = T_BORDER;
        do {
            NEEDBITS(3)
            pp_st_u32(ll + 4 * pp_ld_u32(bt), b & 7);
            j++;
            b >>= 3;
            k -= 3;
            bt += 4;
        } while (j != nb);
    }
    if (j < 19) {
        bt = T_BORDER + 4 * j;
        do {
            pp_st_u32(ll + 4 * pp_ld_u32(bt), 0);
            bt += 4;
        } while (bt < T_CPLENS);
    }
    pp_st_u32(fp + 0x78, 7);
    r = (s32)CI(0x80004D98u, "iiiiiii", "huft_build", 7, A(ll), A(19), A(19), A(0), A(0), A(fp + 0x80), A(fp + 0x78));
    if (r != 0) {
        pp_st_u32(G_USED, 0);
        return r;
    }
    n = pp_ld_u32(fp + 0x6C) + pp_ld_u32(fp + 0x68);
    pp_st_u32(fp + 0x84, n);
    pp_st_u32(fp + 0x88, pp_ld_u16(T_MASK + pp_ld_u32(fp + 0x78) * 2));
    l = 0;
    i = 0;
    if (n != 0) {
        do {
            NEEDBITS(pp_ld_u32(fp + 0x78))
            td = (b & pp_ld_u32(fp + 0x88)) * 8 + pp_ld_u32(fp + 0x80);
            pp_st_u32(fp + 0x7C, td);
            j = pp_ld_u8(td + 1);
            b = SR(b, j);
            k -= j;
            j = pp_ld_u16(td + 4);
            if (j < 16) {
                pp_st_u32(ll + 4 * i, j);
                i++;
                l = j;
            } else if (j == 16) {
                NEEDBITS(2)
                j = (b & 3) + 3;
                b >>= 2;
                k -= 2;
                if (n < i + j) return 1;
                while (j--) {
                    pp_st_u32(ll + 4 * i, l);
                    i++;
                }
            } else if (j == 17) {
                NEEDBITS(3)
                j = (b & 7) + 3;
                b >>= 3;
                k -= 3;
                if (n < i + j) return 1;
                l = 0;
                while (j--) {
                    pp_st_u32(ll + 4 * i, 0);
                    i++;
                }
            } else {
                NEEDBITS(7)
                j = (b & 0x7F) + 11;
                b >>= 7;
                k -= 7;
                if (n < i + j) return 1;
                l = 0;
                while (j--) {
                    pp_st_u32(ll + 4 * i, 0);
                    i++;
                }
            }
        } while (i < pp_ld_u32(fp + 0x84));
    }
    pp_st_u32(G_USED, 0x4F0);
    pp_st_u32(G_BITBUF, b);
    pp_st_u32(G_BITCNT, k);
    pp_st_u32(fp + 0x78, pp_ld_u32(T_LBITS));
    r = (s32)CI(0x80004D98u, "iiiiiii", "huft_build", 7, A(ll), A(pp_ld_u32(fp + 0x6C)), A(257), A(T_CPLENS),
                A(T_CPLEXT), A(fp + 0x80), A(fp + 0x78));
    if (r != 0) {
        pp_st_u32(G_USED, 0);
        return r;
    }
    pp_st_u32(fp + 0x74, pp_ld_u32(T_DBITS));
    r = (s32)CI(0x80004D98u, "iiiiiii", "huft_build", 7, A(pp_ld_u32(fp + 0x6C) * 4 + ll), A(pp_ld_u32(fp + 0x68)),
                A(0), A(T_CPDIST), A(T_CPDEXT), A(fp + 0x7C), A(fp + 0x74));
    if (r != 0) {
        pp_st_u32(G_USED, 0);
        return r;
    }
    r = (s32)CI(0x80005464u, "iiii", "inflate_codes", 4, A(pp_ld_u32(fp + 0x80)), A(pp_ld_u32(fp + 0x7C)),
                A(pp_ld_u32(fp + 0x78)), A(pp_ld_u32(fp + 0x74)));
    if (r != 0) return r < 0 ? r : 1;
    pp_st_u32(G_USED, 0);
    return 0;
}

/* 0x800064D4 inflate_block(int *e) */
s32 bi_inflate_block(u32 ep)
{
    PP_FRAME_ROM(fp, 0x28);
    u32 k = pp_ld_u32(G_BITCNT), b = pp_ld_u32(G_BITBUF), t;
    pp_st_u32(fp + 0x28, ep);
    NEEDBITS(1)
    k -= 1;
    pp_st_u32(ep, b & 1);
    b >>= 1;
    NEEDBITS(2)
    t = b & 3;
    b >>= 2;
    pp_st_u32(G_BITBUF, b);
    pp_st_u32(G_BITCNT, k - 2);
    if (t == 2) return (s32)CI(0x80005D44u, "", "inflate_dynamic", 0);
    if (t == 0) return (s32)CI(0x8000595Cu, "", "inflate_stored", 0);
    if (t == 1) return (s32)CI(0x80005B7Cu, "", "inflate_fixed", 0);
    return 1;
}

/* 0x80006678 inflate_loop: e at sp+0x24 */
s32 bi_inflate_loop(void)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(G_BITCNT, 0);
    pp_st_u32(G_BITBUF, 0);
    do {
        if (CI(0x800064D4u, "i", "inflate_block", 1, A(fp + 0x24)) != 0) return 1;
    } while (pp_ld_u32(fp + 0x24) == 0);
    return 0;
}

/* 0x800066D4 inflate_refill: message at sp+0x3C */
u32 bi_inflate_refill(void)
{
    PP_FRAME_ROM(fp, 0x40);
    u32 fill, p;
    while ((s32)CI(0x80007270u, "iii", "osRecvMesg", 3, A(G_MQ), A(fp + 0x3C), A(0)) == -1) {
    }
    if (pp_ld_u32(G_TOGGLE) != 0) {
        pp_st_u32(G_INPTR, BUF_A);
        fill = BUF_B;
        pp_st_u32(G_TOGGLE, 0);
    } else {
        pp_st_u32(G_TOGGLE, 1);
        pp_st_u32(G_INPTR, BUF_B);
        fill = BUF_A;
    }
    p = pp_ld_u32(G_INPTR);
    pp_st_u32(G_INEND, p + 0x1000);
    pp_st_u32(G_SRC, pp_ld_u32(G_SRC) + 0x1000);
    CV(0x800084E0u, "ii", "osInvalDCache", 2, A(p), A(0x1000));
    CI(0x80008630u, "iiiiiii", "osPiStartDma", 7, A(G_PIMB), A(0), A(0), A(pp_ld_u32(G_SRC)), A(fill), A(0x1000), A(G_MQ));
    pp_st_u32(G_INPTR, pp_ld_u32(G_INPTR) + 2);
    p = pp_ld_u32(G_INPTR);
    return (u32)pp_ld_u8(p - 1) << 8 | pp_ld_u8(p - 2);
}

/* 0x8000697C inflate_ram(src, len, dst): the pool is a 0x2EE0-byte heap block (0x800CC3C0 / 0x800960D4);
 * returns the number of bytes written */
u32 bi_inflate_ram(u32 src, u32 len, u32 dst)
{
    PP_FRAME_ROM(fp, 0x20);
    u32 h;
    pp_st_u32(fp + 0x28, dst);
    pp_st_u32(G_OUTPTR, dst);
    pp_st_u32(G_INPTR, src);
    pp_st_u32(G_INEND, pp_ld_u32(G_INPTR) + len);
    h = CI(0x800CC3C0u, "ii", "heap_alloc_top", 2, A(0), A(0x2EE0));
    pp_st_u32(fp + 0x1C, h);
    CV(0x80004D50u, "ii", "huft_pool_init", 2, A(h), A(0x2EE0));
    CI(0x80006678u, "", "inflate_loop", 0);
    CV(0x800960D4u, "i", "heap_free_locked", 1, A(pp_ld_u32(fp + 0x1C)));
    return pp_ld_u32(G_OUTPTR) - pp_ld_u32(fp + 0x28);
}

/* ---- dispatch entries (installed by boot_install() through boot_adapters.c, and by hand_boot_register()) ---- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define I(k) (a[k].v.i)
static PPRet t_pool(const PPArg *a)   { RET0; bi_huft_pool_init(I(0), I(1)); return r; }
static PPRet t_alloc(const PPArg *a)  { RET0; r.i = bi_huft_alloc(I(0)); return r; }
static PPRet t_build(const PPArg *a)  { RET0; r.i = (u32)bi_huft_build(I(0), I(1), I(2), I(3), I(4), I(5), I(6)); return r; }
static PPRet t_codes(const PPArg *a)  { RET0; r.i = (u32)bi_inflate_codes(I(0), I(1), I(2), I(3)); return r; }
static PPRet t_stored(const PPArg *a) { RET0; (void)a; r.i = (u32)bi_inflate_stored(); return r; }
static PPRet t_fixed(const PPArg *a)  { RET0; (void)a; r.i = (u32)bi_inflate_fixed(); return r; }
static PPRet t_dyn(const PPArg *a)    { RET0; (void)a; r.i = (u32)bi_inflate_dynamic(); return r; }
static PPRet t_block(const PPArg *a)  { RET0; r.i = (u32)bi_inflate_block(I(0)); return r; }
static PPRet t_loop(const PPArg *a)   { RET0; (void)a; r.i = (u32)bi_inflate_loop(); return r; }
static PPRet t_refill(const PPArg *a) { RET0; (void)a; r.i = bi_inflate_refill(); return r; }
static PPRet t_ram(const PPArg *a)    { RET0; r.i = bi_inflate_ram(I(0), I(1), I(2)); return r; }
#define E(nm, ad, sg, rt, fn) static const PPPortInfo hi_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(huft_pool_init,  0x80004D50u, "ii",      'v', t_pool)
E(huft_alloc,      0x80004D6Cu, "i",       'i', t_alloc)
E(huft_build,      0x80004D98u, "iiiiiii", 'i', t_build)
E(inflate_codes,   0x80005464u, "iiii",    'i', t_codes)
E(inflate_stored,  0x8000595Cu, "",        'i', t_stored)
E(inflate_fixed,   0x80005B7Cu, "",        'i', t_fixed)
E(inflate_dynamic, 0x80005D44u, "",        'i', t_dyn)
E(inflate_block,   0x800064D4u, "i",       'i', t_block)
E(inflate_loop,    0x80006678u, "",        'i', t_loop)
E(inflate_refill,  0x800066D4u, "",        'i', t_refill)
E(inflate_ram,     0x8000697Cu, "iii",     'i', t_ram)
#undef E
const PPPortInfo *const boot_inflate_entries[] = {
    &hi_huft_pool_init, &hi_huft_alloc, &hi_huft_build, &hi_inflate_codes, &hi_inflate_stored, &hi_inflate_fixed,
    &hi_inflate_dynamic, &hi_inflate_block, &hi_inflate_loop, &hi_inflate_refill, &hi_inflate_ram, NULL
};
