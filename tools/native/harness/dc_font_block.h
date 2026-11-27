/*
 * dc_font_block.h -- the font block of the current font, completed in the case's entry image (dc_native_complete, dc_iface.h).
 *
 * The original reads the words of a font block it needs (the glyph records of the characters it draws); the native font objects (game/native/nat_font.c)
 * decode the header, the glyph records and the kerning rows of the whole block when the font is first asked for, so they read words the recording does not
 * hold (the header's glyph count among them), and so does the reference when a variant makes the original take a path that reads more of the block (a
 * forced refresh). The game's memory holds the whole block: its words are the resource file of the font (ids 38..53, data/res/NNN_*.bin of the resources the
 * harness runs with, RUSH_RESOURCES), loaded as it is. The block is found as the game finds it: text.font_slot (0x80149780) names a resource slot
 * (res_slots, 0x80156D38, 20 bytes each) whose word at +0x0C is the address of the word that holds the block's address. The file is the one that every word
 * the case holds of the block equals (at least one word); each word of the block the case does not hold is then taken from it. A word the case holds keeps
 * its recorded value, and a word the case does not hold is no change of the call.
 *
 * Every other resource slot that holds a font (its type byte 38..53) gets its block from that font's file the same way.
 * Used by the identity module (the reference run of a perturbed variant) and by the native module alike, so both sides see the same block.
 */
#ifndef DC_FONT_BLOCK_H
#define DC_FONT_BLOCK_H
#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include "pp_rt.h"

#define DC_TEXT_FONT_SLOT 0x80149780u
#define DC_RES_SLOTS 0x80156D38u
#define DC_RES_SLOT_SIZE 20u

static inline u32 dc_img_word(const u8 *rdram, u32 n64)
{
    const u8 *b = rdram + (n64 & 0x1FFFFFFFu);

    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
}

static inline int dc_word_held(const u32 *w, u32 n, u32 a)
{
    for (u32 i = 0; i < n; i++)
        if ((0x80000000u | w[3 * i]) == a) return 1;
    return 0;
}

/* 1 when every held word of the block equals the file (at least one held); with `slack` N, also when at most N held words differ and more than 2N others
 * equal: a perturbed variant changes up to three entry words, bytes of the block among them, and the block is still that font's file (a changed word keeps
 * its case value: only words the case does not hold come from the file) */
static inline int dc_font_file_fits_n(const u8 *file, u32 size, u32 addr, const u32 *w, u32 n, int slack)
{
    int held = 0, differ = 0;

    for (u32 i = 0; i < n; i++) {
        u32 a = 0x80000000u | w[3 * i];

        if (a >= addr && a + 4 <= addr + size) {
            const u8 *b = file + (a - addr);

            if (w[3 * i + 1] != ((u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3])) {
                if (++differ > slack) return 0;
            } else {
                held++;
            }
        }
    }
    return differ == 0 ? held > 0 : held > 2 * slack;
}

static inline int dc_font_file_fits(const u8 *file, u32 size, u32 addr, const u32 *w, u32 n)
{
    return dc_font_file_fits_n(file, size, addr, w, n, 0);
}

/* completes the block at addr from the font file `id` (38..53), or, for id -1, from the font file that every held word of the block equals (at least one);
 * 1 when a file was used */
static inline int dc_font_block_fill_n(u8 *rdram, const u32 *w, u32 n, u32 addr, int id, int slack)
{
    const char *root = getenv("RUSH_RESOURCES");
    int lo = id < 0 ? 38 : id, hi = id < 0 ? 53 : id;

    if (!root) return 0;
    for (int k = lo; k <= hi; k++) {
        char pattern[1024];
        glob_t g;
        FILE *f;
        u8 *file;
        u32 size;
        int used = 0;

        snprintf(pattern, sizeof pattern, "%s/data/res/%03d_*.bin", root, k);
        if (glob(pattern, 0, NULL, &g) != 0) continue;
        f = g.gl_pathc == 1 ? fopen(g.gl_pathv[0], "rb") : NULL;
        globfree(&g);
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        size = (u32)ftell(f);
        fseek(f, 0, SEEK_SET);
        file = (u8 *)malloc(size + 4);
        if (file && fread(file, 1, size, f) == size) {
            int fits = dc_font_file_fits_n(file, size & ~3u, addr, w, n, slack);
            /* a named file: every held word must equal it (none held is fine: the slot's type names the resource) */
            if (id >= 0 && !fits && slack == 0) {
                fits = 1;
                for (u32 i = 0; i < n && fits; i++) {
                    u32 a = 0x80000000u | w[3 * i];
                    if (a >= addr && a + 4 <= addr + (size & ~3u)) {
                        const u8 *b = file + (a - addr);
                        if (w[3 * i + 1] != ((u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3])) fits = 0;
                    }
                }
            }
            if (fits) {
                for (u32 off = 0; off + 4 <= size && addr + off + 4 <= 0x80800000u; off += 4) {
                    u32 a = addr + off;
                    u8 *b = rdram + (a & 0x1FFFFFFFu);

                    if (!dc_word_held(w, n, a)) {
                        b[0] = file[off]; b[1] = file[off + 1]; b[2] = file[off + 2]; b[3] = file[off + 3];
                    }
                }
                used = 1;
            }
        }
        free(file);
        fclose(f);
        if (used) return 1;
    }
    return 0;
}

/* the file every held word equals (a named file: none held is fine too); else the file all but one, two or three held words equal (perturbed bytes of the block) */
static inline int dc_font_block_fill(u8 *rdram, const u32 *w, u32 n, u32 addr, int id)
{
    return dc_font_block_fill_n(rdram, w, n, addr, id, 0) ||
           dc_font_block_fill_n(rdram, w, n, addr, id, 1) || dc_font_block_fill_n(rdram, w, n, addr, id, 2) || dc_font_block_fill_n(rdram, w, n, addr, id, 3);
}

/* the block a resource slot names: its word at +0x0C is the address of the word that holds the block's address; 0 when the case does not hold the chain */
static inline u32 dc_font_slot_block(const u8 *rdram, const u32 *w, u32 n, u32 slot)
{
    u32 handle, addr;

    if (slot >= 64u || !dc_word_held(w, n, DC_RES_SLOTS + slot * DC_RES_SLOT_SIZE + 12u)) return 0;
    handle = dc_img_word(rdram, DC_RES_SLOTS + slot * DC_RES_SLOT_SIZE + 12u);
    if (handle < 0x80000000u || handle >= 0x80800000u || !dc_word_held(w, n, handle)) return 0;
    addr = dc_img_word(rdram, handle);
    if (addr < 0x80000000u || addr >= 0x80800000u) return 0;
    return addr;
}

/* The current font's block (text.font_slot), from the file its held words equal; then the block of every other slot whose resource type (the byte at +6)
 * is a font (38..53), from that font's file: a function that selects another font (font_size_set, a HUD clock) reads that block too, and a perturbed
 * variant can take that path where its seed never did. */
static inline void dc_font_block_complete(u8 *rdram, const u32 *w, u32 n)
{
    u32 cur = 64u;

    if (dc_word_held(w, n, DC_TEXT_FONT_SLOT)) {
        u32 addr;

        cur = dc_img_word(rdram, DC_TEXT_FONT_SLOT);
        if ((addr = dc_font_slot_block(rdram, w, n, cur)) != 0) dc_font_block_fill(rdram, w, n, addr, -1);
    }
    for (u32 slot = 0; slot < 64u; slot++) {
        u32 tw = DC_RES_SLOTS + slot * DC_RES_SLOT_SIZE + 4u, addr;
        int type;

        if (slot == cur || !dc_word_held(w, n, tw)) continue;
        type = (int)(dc_img_word(rdram, tw) >> 8 & 0xFFu);
        if (type < 38 || type > 53) continue;
        if ((addr = dc_font_slot_block(rdram, w, n, slot)) != 0) dc_font_block_fill(rdram, w, n, addr, type);
    }
}

#endif
