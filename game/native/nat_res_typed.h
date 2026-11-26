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
/* Byte resources: the MusyX data (the sound groups and the resource pool that audio_init loads as resources 6 and 7, and song n, resource n + 10, that
 * music_start loads). The sound code walks them by offsets from the first byte (big-endian fields), so the native form of such a
 * resource is the decoded file itself: nat_res_bytes_attach decodes it into a buffer of its own and makes that buffer the home of the block's bytes at
 * `base` (an address of the block reads the buffer, a pointer into it maps back to the address). NULL when the run holds no file store (a test state), the
 * resource is no byte resource, or the file does not decode. The buffer goes with the slot's other objects (nat_res_typed_drop / _forget / _reset). */
#define NAT_RES_SOUND_GROUPS 6
#define NAT_RES_SOUND_POOL 7
#define NAT_RES_SAMPLE_RECORDS 8         /* not a byte resource: SampleRecord records (the root sample_records), which the sound code reads and writes by field */
#define NAT_RES_SONG_FIRST 10
#define NAT_RES_SONGS 12
int nat_res_is_bytes(int res_id);
const u8 *nat_res_bytes_attach(int slot, int res_id, int method, u32 base, u32 cap);
const u8 *nat_res_bytes(int slot);                       /* the buffer of slot `slot`'s byte resource, NULL when it holds none */
void nat_res_typed_drop(int slot);                       /* the slot's objects go */
void nat_res_typed_forget(u32 addr, u32 size);           /* the block [addr, addr + size) is freed: the objects made at an address inside go */
void nat_res_typed_reset(void);                          /* every slot's objects go (a new test state) */
#endif
