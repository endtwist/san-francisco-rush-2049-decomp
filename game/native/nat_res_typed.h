/*
 * nat_res_typed.h -- the typed loader objects of an OBJS resource slot (models, textures, palettes) on the native state.
 *
 * res_slot_fixup parses the chunk table of the resource that res_load put into the heap block; the words of the block (the residue) are what address-based
 * code reads. The typed members that name the tables (model_tabs[slot].ptr, texture_tabs[slot].first, palette_tabs[slot].pal) must point at the records
 * of the native loader instead (NlModel, NlTexture, NlPalette of game/native/loaders), not at big-endian bytes. nat_res_typed_attach decodes the resource
 * file again, loads it with nl_res_load at the block's address (the relocation flags and mirror state the original loader used), and registers the
 * loader's three record arrays and its texture-load and object chunks in the address map as pointer-only entries ("map": an address resolves to the
 * loader's object and back; no byte of the block comes from them, the block's words stay the game's memory). The image chunk (texels and colours, which
 * NlTexture.image and NlPalette.colors point into and the game draws into) is a byte-holding entry: the chunk is the one home of those bytes, an address in
 * it reads and writes the chunk. The objects live until the block is freed
 * (heap_free hook), the slot is loaded again, or the table is moved (res_slot_fixup with first = 0 makes them again at the new address).
 */
#ifndef NAT_RES_TYPED_H
#define NAT_RES_TYPED_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/loaders/nl_core.h"
#include "native/loaders/nl_objs.h"

/* The loader's OBJS container of slot `slot` made from resource `res_id` (decoded by `method`) at block address `base` (`cap` bytes); NULL when the run holds no
 * file store (a test state) or the resource is no OBJS container, or the file does not load. */
const NlObjs *nat_res_typed_attach(int slot, int res_id, int method, u32 base, u32 cap, u32 flags, int mirror, int first);
void nat_res_typed_drop(int slot);                       /* the slot's objects go */
void nat_res_typed_forget(u32 addr, u32 size);           /* the block [addr, addr + size) is freed: the objects made at an address inside go */
void nat_res_typed_reset(void);                          /* every slot's objects go (a new test state) */
#endif
