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

/* The loader's OBJS container of slot `slot` made from resource `res_id` (decoded by `method`) in the heap block `block` (`cap` bytes); NULL when the run holds no
 * file store (a test state) or the resource is no OBJS container, or the file does not load. */
const NlObjs *nat_res_typed_attach(int slot, int res_id, int method, void *block, u32 cap, u32 flags, int mirror, int first);
/* Byte resources: the language texts (resources 0..5, one per language: lang_init / lang_res_swap load language n as resource n, and lang_text_parse reads
 * and relocates the tables in place as big-endian words) and the MusyX data (the sound groups, the resource pool and the sample records that audio_init loads as resources 6, 7 and 8, and song n,
 * resource n + 10, that music_start loads). The sound code walks them by offsets from the first byte (big-endian fields), so the native form of such a
 * resource is the decoded file itself: nat_res_bytes_attach decodes it into a buffer of its own and makes that buffer the home of the block's bytes at
 * `base` (an address of the block reads the buffer, a pointer into it maps back to the address). NULL when the run holds no file store (a test state), the
 * resource is no byte resource, or the file does not decode. The buffer goes with the slot's other objects (nat_res_typed_drop / _forget / _reset). */
#define NAT_RES_LANG_FIRST 0
#define NAT_RES_LANGS 6
#define NAT_RES_SOUND_GROUPS 6
#define NAT_RES_SOUND_POOL 7
#define NAT_RES_SAMPLE_RECORDS 8
#define NAT_RES_SONG_FIRST 10
#define NAT_RES_SONGS 12
int nat_res_is_bytes(int res_id);
const u8 *nat_res_bytes_attach(int slot, int res_id, int method, void *block, u32 cap);
/* the byte resource of slot `slot` made from bytes a state import already holds (the `size` bytes at `base` of a loaded resource's block), so the block's
 * bytes have the home nat_res_bytes_attach gives them in the running game; it goes as the attached ones do (nat_res_typed_drop / _forget / _reset) */
const u8 *nat_res_bytes_adopt(int slot, void *block, const u8 *bytes, u32 size);
const u8 *nat_res_bytes(int slot);                       /* the buffer of slot `slot`'s byte resource, NULL when it holds none */
void nat_res_typed_drop(int slot);                       /* the slot's objects go */
void nat_res_typed_forget(const void *block, u32 size);  /* the block (size bytes) is freed or loaded again: the objects made inside it go */
void nat_res_typed_reset(void);                          /* every slot's objects go (a new test state) */
/* the export tools (the G-ram image, tools/playable/kernel_image.c): every slot's resource serialized at its block (nl_res_serialize: the bytes the
 * original's loader leaves there, its typed records with their pointers as addresses) over an image of the console memory of `size` bytes, and over
 * that the game's records over the block's bytes (the views the game reads and writes them through after the load) */
void nat_res_typed_image(u8 *img, u32 size);
/* The test harness's view of the loader objects at their original places (the address map of an attached state): called with each record array and chunk
 * of a slot as it is made (origin, the original's bytes, the host object) and with each host object as its slot is dropped; NULL in the game. */
extern void (*nat_res_typed_map_hook)(u32 origin, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what);
extern void (*nat_res_typed_unmap_hook)(const void *host);
#endif
