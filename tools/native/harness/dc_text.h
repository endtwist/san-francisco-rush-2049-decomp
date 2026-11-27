/*
 * dc_text.h -- the text state for the harness (dc-pre: dc_text_prepare();): everything a function that draws or measures text (and the callees it runs for
 * real: text_width, text_draw, text_glyphs_emit, text_font_set) reaches in the state import's tokens.
 *
 *   dc_font_prepare            the font header's table_count byte, which the original never reads (dc_font.h)
 *   nat_font_attach            text.bank / text.glyphs become the metrics objects made from the font block's words
 *   dc_texture_banks_prepare   the texture banks' directory arrays (dc_tex_banks.h)
 *   dc_text_pages_view         the glyph page textures of the font's bank
 */
#ifndef DC_TEXT_H
#define DC_TEXT_H
#include "../tools/native/harness/nat_ser.h"
#include "dc_font.h"
#include "rdl_args.h"
#include "dc_tex_banks.h"
#include "native/nat_res.h"
#include "native/nat_res_typed.h"
#include <stdlib.h>
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("runtime/pp_mem.h")
#include "runtime/pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif

int gc_res_open(const char *dir);      /* game/core/core.c */
int gc_res_is_open(void);

/* the cartridge bytes a loader puts into a block, at the block's address in the image the native state is exported over (native/nat_res.h nat_res_offline_sink):
 * the words of the block that no member holds are the image's, as on the attached state they are the residue's */
static void dc_res_offline_sink(const void *dst, const void *src, u32 n)
{
    u32 n64 = nat_map_n64(dst);
    const u8 *b = (const u8 *)src;
    u32 a = n64 & ~3u;

    for (; a < n64 + n; a += 4) {       /* through the state's word writes (nat_patch_words): what the native code reads back (a member or object that stands on the block, the snapshot) */
        u32 w = nat_peek_u32(a), ph = a & 0x1FFFFFFFu;
        int k;

        for (k = 0; k < 4; k++)
            if (a + (u32)k >= n64 && a + (u32)k < n64 + n)
                w = (w & ~(0xFFu << (24 - 8 * k))) | ((u32)b[a + (u32)k - n64] << (24 - 8 * k));
        nat_patch_words(&ph, &w, 1);
    }
    if (n64 >= 0x80000000u && n64 < 0x80000000u + GC_RDRAM_SIZE && n <= 0x80000000u + GC_RDRAM_SIZE - n64)
        memcpy(pp_p(n64, n), src, n);   /* and the image the state is exported over: the bytes no member holds keep these */
}

/* a MusyX bank (resources 6..8, byte data of the sound code) loads into a block: the recorded session's members over its words leave the model */
static void dc_res_bank(const void *block, u32 n) { nat_exclude_roots(nat_map_n64(block), n); }

/* the resources folder the font loader reads ($RUSH_RESOURCES), opened once: a screen callback's first frame loads its font (text_font_set), which runs the
 * resource loader for real: its typed records (nat_res_typed_attach) are made from the resources folder, its bytes go to the image (dc_res_offline_sink) */
static inline void dc_text_resources_open(void)
{
    if (!gc_res_is_open())
        gc_res_open(getenv("RUSH_RESOURCES") != NULL ? getenv("RUSH_RESOURCES") : ".");
    nat_res_offline_sink = dc_res_offline_sink;
    nat_res_typed_map_hook = nat_foreign_add;
    nat_res_typed_unmap_hook = nat_foreign_remove;
    nat_res_bank_hook = dc_res_bank;
}

static inline void dc_text_prepare(void)
{
    dc_font_prepare();
    nat_font_attach();
    dc_texture_banks_prepare();
    dc_text_pages_view();
}

/* a screen callback that changes the font (font_size_set, text_font_set) and draws with it: those two are answered (the answered loader brings the font in as the
 * recorded words of its block), so the font tables, the bank and the glyph page textures are made again from those words after each of them (dc_answer_hook,
 * dc_main.c), as dc_text_prepare made them for the font of the entry */
extern void (*dc_answer_hook)(u32 addr);
static void dc_text_font_answered_(u32 addr)
{
    if (addr == 0x800B4200u || addr == 0x800B42F0u)     /* text_font_set, font_size_set */
        dc_text_prepare();
}
static inline void dc_text_prepare_after_font_answers(void)
{
    dc_text_prepare();
    dc_answer_hook = dc_text_font_answered_;
}
#endif
