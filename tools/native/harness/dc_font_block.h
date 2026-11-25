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

static inline int dc_font_file_fits(const u8 *file, u32 size, u32 addr, const u32 *w, u32 n)
{
    int held = 0;

    for (u32 i = 0; i < n; i++) {
        u32 a = 0x80000000u | w[3 * i];

        if (a >= addr && a + 4 <= addr + size) {
            const u8 *b = file + (a - addr);

            if (w[3 * i + 1] != ((u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3])) return 0;
            held++;
        }
    }
    return held > 0;
}

static inline void dc_font_block_complete(u8 *rdram, const u32 *w, u32 n)
{
    const char *root = getenv("RUSH_RESOURCES");
    u32 slot, handle, addr;

    if (!root || !dc_word_held(w, n, DC_TEXT_FONT_SLOT)) return;
    slot = dc_img_word(rdram, DC_TEXT_FONT_SLOT);
    if (slot >= 64u) return;
    if (!dc_word_held(w, n, DC_RES_SLOTS + slot * DC_RES_SLOT_SIZE + 12u)) return;
    handle = dc_img_word(rdram, DC_RES_SLOTS + slot * DC_RES_SLOT_SIZE + 12u);
    if (handle < 0x80000000u || handle >= 0x80800000u || !dc_word_held(w, n, handle)) return;
    addr = dc_img_word(rdram, handle);
    if (addr < 0x80000000u || addr >= 0x80800000u) return;
    for (int id = 38; id <= 53; id++) {
        char pattern[1024];
        glob_t g;
        FILE *f;
        u8 *file;
        u32 size;

        snprintf(pattern, sizeof pattern, "%s/data/res/%03d_*.bin", root, id);
        if (glob(pattern, 0, NULL, &g) != 0) continue;
        f = g.gl_pathc == 1 ? fopen(g.gl_pathv[0], "rb") : NULL;
        globfree(&g);
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        size = (u32)ftell(f);
        fseek(f, 0, SEEK_SET);
        file = (u8 *)malloc(size + 4);
        if (file && fread(file, 1, size, f) == size && dc_font_file_fits(file, size & ~3u, addr, w, n)) {
            for (u32 off = 0; off + 4 <= size && addr + off + 4 <= 0x80800000u; off += 4) {
                u32 a = addr + off;
                u8 *b = rdram + (a & 0x1FFFFFFFu);

                if (!dc_word_held(w, n, a)) {
                    b[0] = file[off]; b[1] = file[off + 1]; b[2] = file[off + 2]; b[3] = file[off + 3];
                }
            }
            free(file);
            fclose(f);
            return;
        }
        free(file);
        fclose(f);
    }
}

#endif
