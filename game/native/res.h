/*
 * res.h -- the native resource loaders (game/native/loaders) wired to the native heap and the address map.
 *
 * loader_res_load takes a resource block from the native heap (the payload the game's allocator would give it), loads the
 * resource file into native structs with the block's original address as base, and registers every native array and byte run of the resource in
 * the harness's address map as a foreign object at the address it would have in the console memory, so the serializer's pointer
 * members resolve into the resource; the loader's own map (nl_res_map) stays what it was. loader_res_release unregisters, frees the heap block and frees the resource.
 */
#ifndef NATIVE_RES_H
#define NATIVE_RES_H
#include "native/heap.h"
#include "native/loaders/nl_core.h"

typedef struct LoaderRes LoaderRes;

/* heap NULL: the default heap. flags / mirror / first as in NlLoadParams. Returns NULL (with *err) when the file does not load or
 * the heap has no room. */
LoaderRes *loader_res_load(Heap *heap, int res_id, const unsigned char *file, size_t size, u32 flags, int mirror, const char **err);
NlRes *loader_res_get(const LoaderRes *r);
void *loader_res_block(const LoaderRes *r);                 /* the payload of the resource's heap block (an arena place; heap_payload_origin: the original's address) */
void loader_res_release(LoaderRes *r);

/* The resource store: the bytes of each resource as the cartridge table holds them (the platform layer fills it from the extracted resources folder;
 * the web build ships those files). res_block_fill is what res_load did with a PI DMA, lzss_decompress or inflate_decompress of the cartridge: it writes
 * resource `res_id` into dst[0..cap) by the method of the game's table (0 raw copy, 1 LZSS, anything else raw DEFLATE) and returns the bytes written, or -1
 * when the resource is not in the store, the stream is bad or the output does not fit. */
void res_store_set(int res_id, const unsigned char *bytes, size_t size);
int res_decode(int res_id, int method, unsigned char *dst, size_t cap);   /* the decoded file only (no write into the game's memory) */
int res_block_fill(int res_id, int method, unsigned char *dst, size_t cap);
int res_decoded_size(int res_id, int method);        /* the bytes the LZSS or DEFLATE decoder writes for resource `res_id` (the size of its extracted file); 0 when the resources folder has none */
u32 n64_res_log_addr(const void *p);                     /* the destination column of the cartridge access log (0 when n64_res_log_addr_of is unset) */
void res_write(void *dst, const void *src, u32 n);   /* cartridge bytes into the game's block dst */
/* A native state backed by a memory image (the per-function harness, tools/native/harness/dc_text.h; the attached state of the test and export
 * programs, tools/native/harness/n64_live_view.c) takes the bytes a loader puts into a block through the sink, for the block `dst` names. The bank
 * hook announces a block that takes a MusyX bank (resources 6..8: byte data of the sound code, which the image-backed model holds no member of);
 * res_load calls it for the decoded methods, res_block_fill for the raw copy. The log hook names a block's address in the image. The game sets none. */
extern void (*res_offline_sink)(const void *dst, const void *src, u32 n);
extern void (*res_bank_hook)(const void *block, u32 n);
extern u32 (*n64_res_log_addr_of)(const void *p);
#endif
