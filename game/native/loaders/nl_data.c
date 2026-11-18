/*
 * nl_data.c -- the resource directory (nl_data.h).
 */
#include "nl_data.h"

#define GAMECODE_VRAM 0x8010FD80u
#define BOOT1_VRAM 0x8002AF80u
#define BOOT2_VRAM 0x8002E440u

int nl_resdir_load(NlResDir *d, const u8 *gc, size_t ngc, const u8 *b1, size_t nb1, const u8 *b2, size_t nb2)
{
    if (ngc < 0x80123564u - GAMECODE_VRAM + 4 * NL_RESDIR_COUNT || ngc < 0x8011B5BCu - GAMECODE_VRAM + 4 * NL_RESDIR_COUNT ||
        ngc < 0x801234ACu - GAMECODE_VRAM + NL_RESDIR_COUNT)
        return -1;
    if (nb2 < 0x8002E580u - BOOT2_VRAM + 4 * NL_RESDIR_COUNT || nb2 < 0x8002E860u - BOOT2_VRAM + 1)
        return -1;
    if (nb1 < 0x8002B024u - BOOT1_VRAM + 4)
        return -1;
    for (int i = 0; i < NL_RESDIR_COUNT; i++) {
        d->rom[i] = nl_be32(gc + (0x8011B5BCu - GAMECODE_VRAM) + 4 * i);
        d->method[i] = (s32)nl_be32(gc + (0x80123564u - GAMECODE_VRAM) + 4 * i);
        d->chunked[i] = (s8)gc[(0x801234ACu - GAMECODE_VRAM) + i];
        d->size[i] = nl_be32(b2 + (0x8002E580u - BOOT2_VRAM) + 4 * i);
    }
    d->language = b2[0x8002E860u - BOOT2_VRAM];
    d->overlay_rom[0] = nl_be32(b1 + (0x8002B020u - BOOT1_VRAM));
    d->overlay_rom[1] = nl_be32(b1 + (0x8002B024u - BOOT1_VRAM));
    return 0;
}
