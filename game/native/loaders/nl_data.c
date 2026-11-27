/*
 * nl_data.c -- the resource directory (nl_data.h).
 *
 * The tables live in the data sections of the code images; each is read at its offset in the section's bytes (table origin - section origin).
 */
#include "nl_data.h"

/* the data sections: their link addresses in the original */
#define GAMECODE_ORIGIN 0x8010FD80u        /* origin: the game code's data section */
#define BOOT1_ORIGIN 0x8002AF80u           /* origin: boot data section 1 */
#define BOOT2_ORIGIN 0x8002E440u           /* origin: boot data section 2 */
/* the tables: offsets of their origins in their sections */
#define RES_ROM_OFF (0x8011B5BCu - GAMECODE_ORIGIN)        /* origin: res_rom_addr */
#define RES_METHOD_OFF (0x80123564u - GAMECODE_ORIGIN)     /* origin: res_type_load_method */
#define RES_CHUNKED_OFF (0x801234ACu - GAMECODE_ORIGIN)    /* origin: the chunked-resource flags */
#define RES_SIZE_OFF (0x8002E580u - BOOT2_ORIGIN)          /* origin: res_size_table */
#define LANGUAGE_OFF (0x8002E860u - BOOT2_ORIGIN)          /* origin: the language byte */
#define OVERLAY_ROM_OFF (0x8002B020u - BOOT1_ORIGIN)       /* origin: the two overlay ROM words */

int nl_resdir_load(NlResDir *d, const u8 *gc, size_t ngc, const u8 *b1, size_t nb1, const u8 *b2, size_t nb2)
{
    if (ngc < RES_METHOD_OFF + 4 * NL_RESDIR_COUNT || ngc < RES_ROM_OFF + 4 * NL_RESDIR_COUNT || ngc < RES_CHUNKED_OFF + NL_RESDIR_COUNT)
        return -1;
    if (nb2 < RES_SIZE_OFF + 4 * NL_RESDIR_COUNT || nb2 < LANGUAGE_OFF + 1)
        return -1;
    if (nb1 < OVERLAY_ROM_OFF + 8)
        return -1;
    for (int i = 0; i < NL_RESDIR_COUNT; i++) {
        d->rom[i] = nl_be32(gc + RES_ROM_OFF + 4 * i);
        d->method[i] = (s32)nl_be32(gc + RES_METHOD_OFF + 4 * i);
        d->chunked[i] = (s8)gc[RES_CHUNKED_OFF + i];
        d->size[i] = nl_be32(b2 + RES_SIZE_OFF + 4 * i);
    }
    d->language = b2[LANGUAGE_OFF];
    d->overlay_rom[0] = nl_be32(b1 + OVERLAY_ROM_OFF);
    d->overlay_rom[1] = nl_be32(b1 + OVERLAY_ROM_OFF + 4);
    return 0;
}
