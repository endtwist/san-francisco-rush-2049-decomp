/*
 * nat_res_fill.c -- the resource store and the fill of a resource block (nat_res.h): what res_load's three methods (PI DMA copy, LZSS, DEFLATE) did
 * with the cartridge, on the files of the resources folder.
 */
#include "native/nat_res.h"
#include "native/nat_host.h"
#include "native/types.h"
#include "core.h"
#include <string.h>

#define NAT_RES_STORE_MAX 256

static struct { const unsigned char *bytes; size_t size; } store[NAT_RES_STORE_MAX];

void nat_res_store_set(int res_id, const unsigned char *bytes, size_t size)
{
    if (res_id >= 0 && res_id < NAT_RES_STORE_MAX) {
        store[res_id].bytes = bytes;
        store[res_id].size = size;
    }
}

/* The resources folder is the store of the running game (the web build ships the same files): resource `res_id` sits at the cartridge offset the game's
 * table names (arr_8011B5BC); a raw resource (method 0) is its bytes (the table at arr_8002E580 gives the length), an LZSS or DEFLATE one is the decoded file
 * the extractor wrote (gc_res: kinds lzss / deflate hold the decoded bytes, so the decoders of the game are not run). */
static int fill_from_folder(int res_id, int method, unsigned char *dst, size_t cap)
{
    u32 rom;
    const GcResEntry *e;
    if (!gc_res_is_open() || res_id >= (int)(sizeof arr_8011B5BC / sizeof arr_8011B5BC[0])) return -1;
    rom = (u32)arr_8011B5BC[res_id];
    if (method == 0) {
        u32 n = (u32)arr_8002E580[res_id].unk_0;
        if (n > cap || gc_res_cart_read(rom, dst, n) != 0) return -1;
        return (int)n;
    }
    e = gc_res_find(rom, "deflate");
    if (!e) e = gc_res_find(rom, "lzss");
    if (!e) e = gc_res_find(rom, "raw");
    if (!e) return -1;
    {
        long n = gc_res_file_size(e);
        if (n < 0 || (size_t)n > cap || gc_res_read(e, 0, dst, (u32)n) != n) return -1;
        return (int)n;
    }
}

int nat_res_fill(int res_id, int method, unsigned char *dst, size_t cap)
{
    if (res_id >= 0 && res_id < NAT_RES_STORE_MAX && store[res_id].bytes == NULL && dst != NULL && nat_is_attached()) {
        int n = fill_from_folder(res_id, method, dst, cap);
        if (n > 0) nat_mem_write(nat_map_n64(dst), dst, (u32)n);     /* the words of the block that a member or object holds take the bytes */
        return n;
    }
    if (res_id < 0 || res_id >= NAT_RES_STORE_MAX || store[res_id].bytes == NULL || dst == NULL)
        return -1;
    if (method == 0) {
        size_t n = store[res_id].size;
        if (n > cap)
            return -1;
        memcpy(dst, store[res_id].bytes, n);
        return (int)n;
    }
    if (method == 1)
        return nat_lzss_decompress(store[res_id].bytes, store[res_id].size, dst, cap);
    return nat_inflate_decompress(store[res_id].bytes, store[res_id].size, dst, cap);
}
