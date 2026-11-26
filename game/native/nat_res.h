/*
 * nat_res.h -- the native resource loaders (game/native/loaders) wired to the native heap and the address map.
 *
 * nat_res_load takes a resource block from the native heap (the N64 address the game's allocator would give it), loads the
 * resource file into native structs with that base address, and registers every native array and byte run of the resource in
 * the address map as a foreign object at the N64 address it would have in the console memory. From then on nat_map_host / nat_map_n64
 * (and so the serializer's pointer members) resolve addresses into the resource, and the loader's own map (nl_res_map)
 * stays what it was. nat_res_release unregisters, frees the heap block and frees the resource.
 */
#ifndef NAT_RES_H
#define NAT_RES_H
#include "native/nat_heap.h"
#include "native/loaders/nl_core.h"

typedef struct NatRes NatRes;

/* heap NULL: the default heap. flags / mirror / first as in NlLoadParams. Returns NULL (with *err) when the file does not load or
 * the heap has no room. */
NatRes *nat_res_load(Heap *heap, int res_id, const unsigned char *file, size_t size, u32 flags, int mirror, const char **err);
NlRes *nat_res_get(const NatRes *r);
u32 nat_res_base(const NatRes *r);                    /* N64 address of the resource block */
void nat_res_release(NatRes *r);

/* The resource store: the bytes of each resource as the cartridge table holds them (the platform layer fills it from the extracted resources folder;
 * the web build ships those files). nat_res_fill is what res_load did with a PI DMA, lzss_decompress or inflate_decompress of the cartridge: it writes
 * resource `res_id` into dst[0..cap) by the method of the game's table (0 raw copy, 1 LZSS, anything else raw DEFLATE) and returns the bytes written, or -1
 * when the resource is not in the store, the stream is bad or the output does not fit. */
void nat_res_store_set(int res_id, const unsigned char *bytes, size_t size);
int nat_res_decode(int res_id, int method, unsigned char *dst, size_t cap);   /* the decoded file only (no write into the game's memory) */
int nat_res_fill(int res_id, int method, unsigned char *dst, size_t cap);
int nat_res_decoded_size(int res_id, int method);        /* the bytes the LZSS or DEFLATE decoder writes for resource `res_id` (the size of its extracted file); 0 when the resources folder has none */
u32 nat_res_log_addr(const void *p);                     /* the N64 address of a block, for the cartridge access log only */
void nat_res_write(void *dst, const void *src, u32 n);   /* cartridge bytes into the game's block that dst names */
/* A native state that is not attached to the game's memory (the per-function harness, tools/native/harness/dc_text.h) can still load resources: it sets
 * this sink, which takes the cartridge bytes for the block `dst` names (the image the state is exported over), and the loader's typed records are made
 * from the resources folder as on the attached state (nat_res_typed_attach). The game never sets it. */
extern void (*nat_res_offline_sink)(const void *dst, const void *src, u32 n);
#endif
