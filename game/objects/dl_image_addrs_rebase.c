/*
 * dl_image_addrs_rebase — adds a base offset to addresses inside a display list.
 *
 * Walks the 8-byte commands from start to end. For commands whose opcode is
 * not in the skipped ranges, an opcode 0xFD (G_SETTIMG) and an opcode 0xE1
 * followed by opcode 4 get base added to the low 24 bits of their second word;
 * the top 4 bits are kept.
 *
 * ROM: 0x80096A00 (256 bytes)
 */
#include "pp_rt.h"
#include <stdlib.h>
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

/* one display-list command: two words */
typedef struct DlCmd {
    u32 w0, w1;
} DlCmd;

void dl_image_addrs_rebase(DlCmd *start, DlCmd *end, s32 base);

/* The command after the last one is read as well (the opcode pair test looks one command ahead), so the list must have one more
 * command than [start, end). */
void dl_image_addrs_rebase(DlCmd *start, DlCmd *end, s32 base)
{
    DlCmd *gfx;

    for (gfx = start; gfx < end; gfx++) {
        u8 cmd = (u8)(gfx->w0 >> 24);

        if ((cmd & 0xC0) != 0x40 && (cmd & 0xC0) != 0x80 && (cmd < 9 || cmd >= 64) && (cmd < 192 || cmd >= 214)) {
            u8 next = (u8)(gfx[1].w0 >> 24);

            if (cmd == 0xFD || (cmd == 0xE1 && next == 4))
                gfx->w1 = (gfx->w1 & 0x0F000000u) | ((gfx->w1 + (u32)base) & 0x00FFFFFFu);
        }
    }
}

PPRet pp_thunk_dl_image_addrs_rebase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 n = a[1].v.i > a[0].v.i ? (a[1].v.i - a[0].v.i + 7u) / 8u : 0u;
        DlCmd *dl = (DlCmd *)calloc(n + 1, sizeof *dl);
        u32 k;

        for (k = 0; k <= n; k++) {
            dl[k].w0 = nt_word(a[0].v.i + 8u * k);
            dl[k].w1 = nt_word(a[0].v.i + 8u * k + 4u);
        }
        dl_image_addrs_rebase(dl, dl + n, (s32)a[2].v.i);
        for (k = 0; k < n; k++)
            if (dl[k].w1 != nt_word(a[0].v.i + 8u * k + 4u))
                nt_set_word(a[0].v.i + 8u * k + 4u, dl[k].w1);
        free(dl);
    }
    return r;
}
const PPPortInfo pp_info_dl_image_addrs_rebase = { "dl_image_addrs_rebase", 0x80096A00u, "iii", 'v', 32, pp_thunk_dl_image_addrs_rebase, 'g' };
