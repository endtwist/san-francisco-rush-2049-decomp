/* Rush 2049 per-tile texture key -- C reference (docs/062 sec. 3).
 *
 * key = first 8 bytes of SHA-256 over the canonical byte string below,
 *       printed as 16 upper-case hex digits.
 *
 *   "R2049TEX1"                       9 bytes magic/version
 *   u8  fmt      G_IM_FMT of the tile (0 RGBA, 2 CI, 3 IA, 4 I)
 *   u8  siz      G_IM_SIZ of the tile (0 4b, 1 8b, 2 16b, 3 32b)
 *   u16 w, h     EFFECTIVE image size (big-endian): per axis the tile size
 *                (G_SETTILESIZE) when the axis clamps ((cm & 2) || mask == 0),
 *                else the wrap period 2^mask
 *   u8  mode_s, mode_t   effective address mode: 0 wrap, 1 mirror, 2 clamp
 *   u8  tlut     0 none, 2 RGBA16, 3 IA16 (othermode TEXTLUT when the texel
 *                size is 4/8 bits; any format then indexes the TLUT)
 *   texels       h rows of w texel VALUES as the RDP samples them (row-major,
 *                odd-row TMEM word swap undone, mask/mirror applied):
 *                siz 0/1 -> 1 byte each (index / I / IA value),
 *                siz 2 -> u16 BE, siz 3 -> u32 BE (R,G,B,A).
 *                Texels outside the tile rectangle that the tile's own
 *                load(s) did not write are value 0.
 *   if tlut:     u16 BE n, then n u16 BE palette entries (CI4: the 16
 *                entries of palette `pal`; CI8: all 256)
 *
 * Build/test: tools/content/test_content.py compiles this with
 *   cc -O2 -DTEXKEY_MAIN -o texkey texkey.c
 * and checks it reproduces rdp.texture_key() on real exported textures.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- SHA-256 (FIPS 180-4), self-contained ---- */
typedef struct { uint32_t h[8]; uint64_t len; uint8_t buf[64]; size_t n; } sha256_ctx;
static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
static void sha256_block(sha256_ctx *c, const uint8_t *p) {
    uint32_t w[64], a, b, d, e, f, g, h, cc, t1, t2;
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4*i] << 24 | (uint32_t)p[4*i+1] << 16 | (uint32_t)p[4*i+2] << 8 | p[4*i+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i-15], 7) ^ ROR(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = ROR(w[i-2], 17) ^ ROR(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a = c->h[0]; b = c->h[1]; cc = c->h[2]; d = c->h[3]; e = c->h[4]; f = c->h[5]; g = c->h[6]; h = c->h[7];
    for (int i = 0; i < 64; i++) {
        t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & cc) ^ (b & cc));
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d; c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}
static void sha256_init(sha256_ctx *c) {
    static const uint32_t iv[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(c->h, iv, sizeof iv); c->len = 0; c->n = 0;
}
static void sha256_update(sha256_ctx *c, const void *data, size_t len) {
    const uint8_t *p = data;
    c->len += len;
    while (len) {
        size_t k = 64 - c->n < len ? 64 - c->n : len;
        memcpy(c->buf + c->n, p, k); c->n += k; p += k; len -= k;
        if (c->n == 64) { sha256_block(c, c->buf); c->n = 0; }
    }
}
static void sha256_final(sha256_ctx *c, uint8_t out[32]) {
    uint64_t bits = c->len * 8;
    uint8_t pad = 0x80, z = 0, lb[8];
    sha256_update(c, &pad, 1);
    while (c->n != 56) sha256_update(c, &z, 1);
    for (int i = 0; i < 8; i++) lb[i] = (uint8_t)(bits >> (56 - 8 * i));
    sha256_update(c, lb, 8);
    for (int i = 0; i < 8; i++) { out[4*i] = c->h[i] >> 24; out[4*i+1] = c->h[i] >> 16; out[4*i+2] = c->h[i] >> 8; out[4*i+3] = c->h[i]; }
}

/* ---- the key ---- */
typedef struct {
    uint8_t fmt, siz;          /* tile G_IM_FMT / G_IM_SIZ */
    uint16_t w, h;             /* effective image size */
    uint8_t mode_s, mode_t;    /* 0 wrap, 1 mirror, 2 clamp */
    uint8_t tlut;              /* 0 none, 2 RGBA16, 3 IA16 */
    const uint32_t *texels;    /* w*h texel values (row-major) */
    const uint16_t *pal;       /* tlut entries (NULL if tlut == 0) */
    uint16_t npal;
} r2049_tex;

void r2049_texture_key(const r2049_tex *t, char out[17]) {
    sha256_ctx c;
    uint8_t hdr[16], d[32];
    sha256_init(&c);
    sha256_update(&c, "R2049TEX1", 9);
    hdr[0] = t->fmt; hdr[1] = t->siz; hdr[2] = t->w >> 8; hdr[3] = t->w; hdr[4] = t->h >> 8; hdr[5] = t->h;
    hdr[6] = t->mode_s; hdr[7] = t->mode_t; hdr[8] = t->tlut;
    sha256_update(&c, hdr, 9);
    for (size_t i = 0; i < (size_t)t->w * t->h; i++) {
        uint32_t v = t->texels[i];
        uint8_t b[4] = {v >> 24, v >> 16, v >> 8, v};
        if (t->siz <= 1) sha256_update(&c, b + 3, 1);
        else if (t->siz == 2) sha256_update(&c, b + 2, 2);
        else sha256_update(&c, b, 4);
    }
    if (t->tlut) {
        uint8_t n[2] = {t->npal >> 8, t->npal};
        sha256_update(&c, n, 2);
        for (int i = 0; i < t->npal; i++) { uint8_t e[2] = {t->pal[i] >> 8, t->pal[i]}; sha256_update(&c, e, 2); }
    }
    sha256_final(&c, d);
    for (int i = 0; i < 8; i++) sprintf(out + 2 * i, "%02X", d[i]);
    out[16] = 0;
}

#ifdef TEXKEY_MAIN
/* stdin: records  u8 fmt,siz  u16le w,h  u8 ms,mt,tlut  u16le npal  u32le texels[w*h]  u16le pal[npal]
 * stdout: one key per record */
static int rd(void *p, size_t n) { return fread(p, 1, n, stdin) == n; }
int main(void) {
    uint8_t b[2], m[3];
    uint16_t w, h, np;
    while (rd(b, 2) && rd(&w, 2) && rd(&h, 2) && rd(m, 3) && rd(&np, 2)) {
        uint32_t *tx = malloc(sizeof(uint32_t) * w * h);
        uint16_t *pal = np ? malloc(2 * np) : NULL;
        if (!rd(tx, 4 * (size_t)w * h) || (np && !rd(pal, 2 * np))) return 2;
        r2049_tex t = {b[0], b[1], w, h, m[0], m[1], m[2], tx, pal, np};
        char key[17];
        r2049_texture_key(&t, key);
        puts(key);
        free(tx); free(pal);
    }
    return 0;
}
#endif
