/*
 * nl_data.h -- the resource directory: the tables the resource loader reads from the game image's data sections.
 *
 * Four 183-entry tables describe the resources: the cartridge offset of each, how it is stored
 * (0 raw, 1 LZSS, 2 DEFLATE), whether it is a chunked container the fixup parses and its
 * decoded size; plus the language byte and the cartridge offsets of the two overlays
 * (0x8002B020 / 0x8002B024). They live in the data sections the game loads at start-up (code/gamecode and
 * code/boot of the extracted resources); everything else in those sections (the rest of the game's initialised
 * data: strings, jump tables, the game's own state at start) is not typed here.
 */
#ifndef NL_DATA_H
#define NL_DATA_H

#include "nl_core.h"

#define NL_RESDIR_COUNT 183

typedef struct NlResDir {
    u32 rom[NL_RESDIR_COUNT];        /* cartridge offset of each resource */
    s32 method[NL_RESDIR_COUNT];     /* 0 raw DMA, 1 LZSS, 2 DEFLATE */
    s8  chunked[NL_RESDIR_COUNT];    /* the fixup parses it as an OBJS container */
    u32 size[NL_RESDIR_COUNT];       /* decoded size */
    u8  language;                    /* the language resource requested at start-up */
    u32 overlay_rom[2];              /* front-end overlay, battle-HUD overlay */
} NlResDir;

/* gamecode: the data section; boot2: the boot data; boot1: the boot data.
 * Returns 0, or -1 when a section is too short. */
int nl_resdir_load(NlResDir *d, const u8 *gamecode, size_t ngamecode, const u8 *boot1, size_t nboot1, const u8 *boot2, size_t nboot2);

#endif
