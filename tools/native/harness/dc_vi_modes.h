/*
 * dc_vi_modes.h -- the two VI mode buffers of the viewport for the harness (the hand entries of viewport_setup and update_viewport).
 *
 * bv_mode_build (game/boot/boot_vi.c) builds the mode in force in one of the two OSViMode records of vi_mode_state.custom, which are platform records outside the
 * state model: the image holds them at 0x8002EC00 and 0x8002EC50 (80 bytes each, the libultra layout, the order of the members of OSViMode). The entry reads
 * the 40 words of the image into the records before the call and, after it, writes every word the call changed back to the image through the address
 * accessors, so that the words of the record the original built are compared like any other word.
 */
#ifndef DC_VI_MODES_H
#define DC_VI_MODES_H
#include "n64_thunk.h"
#include "boot/boot_vi.h"

#define DC_VI_CUSTOM 0x8002EC00u
#define DC_VI_WORDS (2 * sizeof(OSViMode) / 4)

static inline void dc_vi_modes_import(u32 before[DC_VI_WORDS])
{
    u32 *w = (u32 *)vi_mode_state.custom;
    u32 i;

    for (i = 0; i < DC_VI_WORDS; i++)
        before[i] = w[i] = nt_rd32(DC_VI_CUSTOM + 4 * i);
}

static inline void dc_vi_modes_export(const u32 before[DC_VI_WORDS])
{
    const u32 *w = (const u32 *)vi_mode_state.custom;
    u32 i;

    for (i = 0; i < DC_VI_WORDS; i++)
        if (w[i] != before[i])
            nt_wr32(DC_VI_CUSTOM + 4 * i, w[i]);
}
#endif
