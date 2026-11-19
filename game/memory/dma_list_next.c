/*
 * dma_list_next — starts the next request of the current DMA list.
 *
 * The list descriptor lives at 0x80153F10: byte +0 active flag, u16 +2 request
 * count, u16 +4 index of the next request, +8 pointer to the request array
 * (12-byte entries: size at +0, cartridge address at +4, RAM address at +8),
 * +12 completion queue. If requests remain, it advances the index and starts
 * a PI read (osPiStartDma, priority 1, message block 0x80161438) for that
 * entry, completing into the queue at 0x80153E68, and returns 1. When the list
 * is exhausted it returns 0 without starting anything.
 *
 * ROM: 0x8008ABE4 (144 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

s32 pp_dma_list_next(void);

/* dma_list_next @ 0x8008ABE4. Native: active / next index are unk_80153F10, the request count unk_80153F12, the request array the
 * word unk_80153F18 (a heap buffer without a record type: a token, its entries are read as N64 words), the completion queue is
 * the fixed OSMesgQueue at 0x80153E68. The PI read stays a ROM-address call (a cartridge read vanishes into the loaders at the
 * switch). Entries are 12 bytes: size at +0, cartridge address at +4, RAM address at +8. */
s32 pp_dma_list_next(void)
{
    u32 reqs;
    u32 index;

    if (unk_80153F10.unk_4 < unk_80153F12) {
        index = unk_80153F10.unk_4;
        unk_80153F10.unk_4 = (u16)(index + 1);
        reqs = nat_map_n64(unk_80153F18) + index * 12u;
        rom_osPiStartDma(0x80161438u, 1, 0, nat_peek_u32(reqs + 4), nat_peek_u32(reqs + 8), nat_peek_u32(reqs + 0), 0x80153E68u);
        return 1;
    }
    return 0;
}

PPRet pp_thunk_dma_list_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dma_list_next();
    return r;
}
const PPPortInfo pp_info_dma_list_next = { "dma_list_next", 0x8008ABE4u, "", 'i', 32, pp_thunk_dma_list_next, 'g' };
