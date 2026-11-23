/*
 * lang_text_parse — sets up the language text tables from the loaded language resource.
 *
 * Gets the resource data (the block of slot lang_res_slot) and fills the text context (lang_text, 40 bytes at 0x8017A4E0) with six tables in order:
 * counts and pointers for tables 0, 1, 2, 3, 4, 5, each count read from the data and the pointer table following it. The pointers of
 * tables 0, 2 and 5 are relocated by adding the data base address.
 *
 * Native form: the data is the byte run lang_data (the language resource as the loader leaves it: big-endian words); the context's table
 * pointers are pointers into it, the counts are members. The relocation adds the data's N64 base address (the value the resource slot
 * reports) to the words of the three pointer tables, which is the format the resource file has.
 *
 * ROM: 0x800A4E58 (444 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void *res_slot_data(s32 index);                /* memory/res_slot_data_get.c */

void pp_lang_text_parse(void);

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
    u32 base = nat_map_n64(data);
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

PPRet pp_thunk_lang_text_parse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_text_parse();
    return r;
}
const PPPortInfo pp_info_lang_text_parse = { "lang_text_parse", 0x800A4E58u, "", 'v', 32, pp_thunk_lang_text_parse, 'g' };
