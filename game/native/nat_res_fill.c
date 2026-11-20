/*
 * nat_res_fill.c -- the resource store and the fill of a resource block (nat_res.h): what res_load's three methods (PI DMA copy, LZSS, DEFLATE) did
 * with the cartridge, on the files of the resources folder.
 */
#include "native/nat_res.h"
#include "native/nat_host.h"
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

int nat_res_fill(int res_id, int method, unsigned char *dst, size_t cap)
{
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
