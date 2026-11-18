/*
 * nl_dl.h -- the display-list passes of the original resource loader, on byte command buffers.
 *
 * Display lists stay byte buffers (they are output for the GPU, not game state). These are the native
 * forms of what res_slot_fixup / res_models_mirror_apply do to them at load time: relocate the address
 * words, rebase the image addresses of the texture-load lists, mark the vertex records, flip the
 * triangle winding in mirror mode. Addresses inside the lists are N64 addresses (0x8xxxxxxx or the
 * 24-bit form the relocation leaves); they are resolved to host memory through the address map.
 *
 * ROM: 0x80096734 dl_relocate, 0x800966D8 dl_vtx_records_mark, 0x80096A00 dl_image_addrs_rebase,
 *      0x800963E8 display_list_traverse, 0x8008AD6C dl_tri_winding_flip.
 */
#ifndef NL_DL_H
#define NL_DL_H

#include "nl_core.h"

/* How many display-list problems a pass met (an address the map could not resolve, a list that ran
 * past the end of its buffer). The passes stop at such a point; the count is what acceptance reports. */
typedef struct NlDlStats {
    int unresolved;
    int overrun;
} NlDlStats;

/*
 * Walk the list at `dl` (to its 0xDF end) and add `base` to the low 24 bits of the address word of every
 * command that carries one; seg < 0 keeps the segment nibble, else it is replaced by seg & 15. The first
 * vertex load also marks its vertex records (flag as in nl_dl_vtx_records_mark). A 0xE0 command with
 * sub-code 1 whose bit (1 << index) is not in `mask` becomes a 0xDE01 branch to its relocated address.
 * `limit` is the end of the buffer `dl` is in.
 */
void nl_dl_relocate(const NlAddrMap *m, u8 *dl, const u8 *limit, u32 base, int seg, int flag, u32 mask,
                    NlDlStats *st);

/* Mark the 16-byte vertex records of the block at the N64 address `vtx`. */
void nl_dl_vtx_records_mark(const NlAddrMap *m, u32 vtx, int flag, NlDlStats *st);

/* Add `base` to the low 24 bits of the address word of every G_SETTIMG and of every 0xE1 followed by
 * opcode 4, over the commands in [start, end). */
void nl_dl_image_addrs_rebase(u8 *start, const u8 *end, u32 base);

/* Mirror mode: walk the list at `dl` (following calls, branches and 0xE1/0x04 pairs) and reverse the
 * winding of every triangle command. */
void nl_dl_flip_winding(const NlAddrMap *m, u8 *dl, NlDlStats *st);

#endif
