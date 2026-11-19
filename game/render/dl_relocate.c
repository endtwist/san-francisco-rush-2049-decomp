/*
 * dl_relocate — relocates the addresses inside a loaded display list.
 *
 * Walks the list (with a ten-entry return stack of its own) and adds `base` to
 * the low 24 bits of the address word of every command that carries one (vertex
 * load, the 0xDA/0xDC/0xDD/0xDE family, 0xE1 pairs and the 0xFD+ image commands).
 * With seg < 0 the existing segment nibble is kept, otherwise it is replaced by
 * seg & 15. The first vertex-load command also passes its relocated address to
 * dl_vtx_records_mark with `flag`. A 0xE0 command with sub-code 1 whose bit
 * (1 << index) is not set in `mask` is rewritten into a 0xDE01 branch to its
 * relocated address.
 *
 * ROM: 0x80096734 (716 bytes)
 */
#include "pp_rt.h"
#include "native/nat.h"
#include "dl_bytes.h"
#include "thunk_words.h"
#include "rom_calls.h"
#undef dl_relocate   /* rom_calls.h names the registry call; this file defines the function */

void dl_relocate(u8 *dl, s32 base, s32 seg, s32 flag, u32 mask);

/* The address word of a command after relocation: `base` added to the low 24 bits; the segment nibble is kept (seg < 0) or replaced by seg. */
static u32 relocated(u32 word, s32 base, s32 seg)
{
    if (seg < 0)
        return (word & 0x0F000000u) | ((word + (u32)base) & 0x00FFFFFFu);
    return ((word + (u32)base) & 0x00FFFFFFu) | (u32)((seg & 15) << 24);
}

/* Walks the display list from `dl` to its end (0xDF) and relocates, in place, the address word of every command that carries one. The first
 * vertex load also marks the vertex records it points to (dl_vtx_records_mark). A 0xE0 command with sub-code 1 whose bit (1 << index) is not in
 * `mask` becomes a 0xDE01 branch to its relocated address. A 0xE1 followed by opcode 4 (the branch) continues the walk one command after the
 * address it carried; a 0xE1 not followed by 4 or 0xDD skips the following command like any other. */
void dl_relocate(u8 *dl, s32 base, s32 seg, s32 flag, u32 mask)
{
    u8 *cmd = dl;
    u32 saved = 0;   /* the ROM leaves this frame slot unset until a 0xE1 stores it */
    u32 target = 0;
    s32 first = 1;

    for (;;) {
        u8 op = cmd[0];

        if (!((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214))) {
            u8 next_op = cmd[8];

            if (op == 1 || op == 221 || op == 222 || op == 218 || op == 220 || (op == 225 && (next_op == 4 || next_op == 221)) || op >= 253) {
                target = relocated(dl_be32(cmd + 4), base, seg);
                dl_put32(cmd + 4, target);
            }
            if (op < 5) {
                if (op == 1) {
                    if (first) {
                        first = 0;
                        dl_vtx_records_mark((s32)target, flag);
                    }
                } else if (op == 4) {
                    cmd = (u8 *)nat_map_host(saved);
                    if (cmd == NULL)
                        return;
                }
            } else {
                switch (op) {
                case 223:
                    return;
                case 224: {
                    u32 first_word = dl_be32(cmd);

                    if (((first_word & 0x00FF0000u) >> 16) == 1 && !((1u << ((first_word & 0xFFFFu) & 31)) & mask)) {
                        target = relocated(dl_be32(cmd + 4), base, seg);
                        dl_put32(cmd, 0xDE010000u);
                        dl_put32(cmd + 4, target);
                    }
                    break;
                }
                case 225:
                    saved = dl_be32(cmd + 4);
                    break;
                default:
                    break;
                }
            }
        }
        cmd += 8;
    }
}

PPRet pp_thunk_dl_relocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkBytes list;

    dl_relocate(thunk_dl_load(&list, a[0].v.i, 8192, 0, 2), (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, a[4].v.i);
    thunk_bytes_store(&list);
    return r;
}
const PPPortInfo pp_info_dl_relocate = { "dl_relocate", 0x80096734u, "iiiii", 'v', 32, pp_thunk_dl_relocate, 'g' };
