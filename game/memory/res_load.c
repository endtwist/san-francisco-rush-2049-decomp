/*
 * res_load — reads a resource slot's data from the cartridge.
 *
 * Resource slots are 20 bytes each from 0x80156D38. The slot's byte +6 (the
 * resource id) indexes a method table at 0x80123564: 0 copies the data with a
 * PI DMA (cache-invalidating the target and waiting on the queue at
 * 0x80035410), 1 uses lzss_decompress, anything else uses inflate_decompress.
 * The source address comes from the table at 0x8011B5BC and, for the DMA, the
 * size from the table at 0x8002E580. The destination is the slot's data word
 * (+12), or the word it points to when the slot's byte +5 is non-zero. Afterwards
 * the slot's byte +0 is set to 1 and pp_res_slot_fixup(slot, 1) parses and
 * relocates the loaded data.
 *
 * Native: the slot and the three tables are the model's arrays. The cartridge is not a native object: the data of resource `type` comes from the
 * resource store (nat_res_fill, nat_res.h: the extracted file, copied, LZSS-decoded or inflated by the table's method) into the block the
 * destination word names. Under the harness the method's callee calls (cache invalidation, PI DMA and the wait on its queue, lzss_decompress,
 * inflate_decompress) are the recorded ones (NAT_CALL), as is the effect of the DMA on the block; in the end state they do not exist.
 *
 * ROM: 0x80097164 (344 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_view.h"
#include "native/nat_res.h"
#include "native/nat_font.h"
#include "native/nat_res_typed.h"
#include "rom_calls.h"

void pp_res_load(s32 index);
void pp_res_slot_fixup(s32 slot, s32 first);

/* res_load @ 0x80097164 */
void pp_res_load(s32 index)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, index);
    u32 type = slot->type;
    s32 method = NAT_AT(arr_80123564, type);
    s32 source = NAT_AT(arr_8011B5BC, type);
    u32 destination = slot->sub != 0 ? nat_word_get(slot->p0C) : slot->p0C;
    if (!NAT_HARNESS()) {
        nat_res_typed_drop((int)index);                                                  /* the slot loads new bytes: its loader objects go, and those of any resource that stood on the block */
        nat_res_typed_forget(destination, nat_heap_block_size(destination));
    }
    NAT_CALL(
        {
            if (method == 0) {
                s32 size = NAT_AT(arr_8002E580, type).unk_0;
                pp_call_i(0x80008460u, "iii", "osInvalICache", 3, pp_ai(destination), pp_ai((u32)size), pp_ai(type * 4u));
                rom_osInvalDCache(destination, (u32)size);
                rom_osPiStartDma(NAT_FRAME_ADDR(8, 0), 0, 0, (u32)source, destination, (u32)size, 0x80035410u);
                rom_osRecvMesg(0x80035410u, 0, 1);
            } else if (method == 1) {
                lzss_decompress(source, destination, (s32)(type * 4u));
            } else {
                pp_call_i(0x800026C0u, "iiii", "inflate_decompress", 4, pp_ai((u32)source), pp_ai(destination), pp_ai(1), pp_ai(type * 4u));
            }
        },
        (void)nat_res_fill((int)type, method, (unsigned char *)nat_map_host(destination), nat_heap_block_size(destination)));
    if (type >= 38 && type < 54)
        nat_font_forget(destination, nat_heap_block_size(destination));     /* a font block holds new bytes: its metrics objects are made again */
    slot->f0 = 1;
    NAT_CALL(res_slot_fixup(index, 1), pp_res_slot_fixup(index, 1));
}

PPRet pp_thunk_res_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_load((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_load = { "res_load", 0x80097164u, "i", 'v', 32, pp_thunk_res_load, 'g' };
