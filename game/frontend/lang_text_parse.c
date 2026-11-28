/*
 * lang_text_parse — sets up the language text tables from the loaded language resource.
 *
 * Takes the block of resource slot lang_res_slot and fills lang_text with six tables in order: for each, a count read from the data and the pointer table that
 * follows it. The pointers of tables 0, 2 and 5 are relocated by adding the data's base address, which is the format the resource file has.
 *
 * Native: the data is the byte run of the language resource as the loader leaves it (big-endian words); the context's table pointers point into it and the counts
 * are members. The base is the slot's data word as the original holds it (the block's origin, a value: res_slot_data_get), so the relocated entries are the
 * original's words; their readers (native/lang_table.h) take an entry less that origin as the string's offset in the block.
 *
 * ROM: 0x800A4E58 (444 bytes)
 */
#include "native/types.h"
#include "native/layout.h"

void *res_slot_data(s32 index);                /* memory/res_slot_data_get.c */
u32 pp_res_slot_data_get(s32 index);           /* memory/res_slot_data_get.c: the slot's data word, the block's origin */

static u32 rd_be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void wr_be32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static const u8 *take_count(const u8 **p, u16 *count)
{
    *count = (u16)rd_be32(*p);
    *p += 4;
    return *p;
}
/* a table of 16-bit entries whose length is rounded up to an even count */
static const u8 *skip_u16_table(const u8 *p, u16 count) { return p + (size_t)((count + 1) & ~1) * 2; }

void pp_lang_text_parse(void)
{
    const u8 *data = (const u8 *)res_slot_data(lang_res_slot);
    u32 base = pp_res_slot_data_get(lang_res_slot);     /* the value the original adds to the entries: the data word of the slot */
    const u8 *p = data;
    s32 i;

    lang_text.strs = (void *)take_count(&p, &lang_text.count0);
    p += (size_t)lang_text.count0 * 4;
    lang_text.header = (void *)take_count(&p, &lang_text.count1);
    p = skip_u16_table(p, lang_text.count1);
    lang_text.strings = (void *)take_count(&p, &lang_text.count2);
    p += (size_t)lang_text.count2 * 4;
    lang_text.data3 = (void *)take_count(&p, &lang_text.count3);
    p = skip_u16_table(p, lang_text.count3);
    lang_text.data4 = (void *)take_count(&p, &lang_text.count4);
    p = skip_u16_table(p, lang_text.count4);
    lang_text.ptrs5 = (void *)take_count(&p, &lang_text.count5);

    for (i = 0; i < lang_text.count0; i++) {
        u8 *w = (u8 *)lang_text.strs + (size_t)i * 4;
        wr_be32(w, rd_be32(w) + base);
    }
    for (i = 0; i < lang_text.count2; i++) {
        u8 *w = (u8 *)lang_text.strings + (size_t)i * 4;
        wr_be32(w, rd_be32(w) + base);
    }
    for (i = 0; i < lang_text.count5; i++) {
        u8 *w = (u8 *)lang_text.ptrs5 + (size_t)i * 4;
        wr_be32(w, rd_be32(w) + base);
    }
}
