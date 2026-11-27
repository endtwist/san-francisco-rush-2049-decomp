/*
 * nat_res_fill.c -- the resource store and the fill of a resource block (nat_res.h): what res_load's three methods (PI DMA copy, LZSS, DEFLATE) did
 * with the cartridge, on the files of the resources folder.
 */
#include "native/nat_host.h"
#include <string.h>
#include <stdlib.h>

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
 * table names (res_rom_addr); a raw resource (method 0) is its bytes (the table at res_size_table gives the length), an LZSS or DEFLATE one is the decoded file
 * the extractor wrote (gc_res: kinds lzss / deflate hold the decoded bytes, so the decoders of the game are not run). */
static int fill_from_folder(int res_id, int method, unsigned char *dst, size_t cap)
{
    u32 rom;
    const GcResEntry *e;
    if (!gc_res_is_open() || res_id >= (int)(sizeof res_rom_addr / sizeof res_rom_addr[0])) return -1;
    rom = (u32)res_rom_addr[res_id];
    if (method == 0) {
        u32 n = (u32)res_size_table[res_id].size;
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

void (*nat_res_offline_sink)(const void *dst, const void *src, u32 n);     /* native/nat_res.h */

/* the decoded file of resource `res_id` into dst[0..cap) from the store (a host test) or the resources folder (the running game); bytes written, or -1 */
int nat_res_decode(int res_id, int method, unsigned char *dst, size_t cap)
{
    if (res_id >= 0 && res_id < NAT_RES_STORE_MAX && store[res_id].bytes == NULL && dst != NULL && (nat_is_attached() || nat_res_offline_sink != NULL))
        return fill_from_folder(res_id, method, dst, cap);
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

int nat_res_decoded_size(int res_id, int method)
{
    const GcResEntry *e;
    long n;

    if (!gc_res_is_open() || res_id < 0 || res_id >= (int)(sizeof res_rom_addr / sizeof res_rom_addr[0]) || method == 0) return 0;
    e = gc_res_find((u32)res_rom_addr[res_id], "deflate");
    if (!e) e = gc_res_find((u32)res_rom_addr[res_id], "lzss");
    if (!e) e = gc_res_find((u32)res_rom_addr[res_id], "raw");
    n = e ? gc_res_file_size(e) : -1;
    return n > 0 ? (int)n : 0;
}

int nat_res_fill(int res_id, int method, unsigned char *dst, size_t cap)
{
    if (res_id >= 0 && res_id < NAT_RES_STORE_MAX && store[res_id].bytes == NULL && dst != NULL && nat_is_attached()) {
        /* the block's bytes are the memory view's: the words that a member or object holds take them, the rest is the residue. `dst` is whatever the address maps to (the
         * residue, or a host object that stands on part of the block), so the file is decoded into a buffer of its own and written through the view */
        u32 n64 = nat_map_n64(dst);
        unsigned char *tmp = (unsigned char *)malloc(cap ? cap : 1);
        int n;
        if (tmp == NULL) return -1;
        n = fill_from_folder(res_id, method, tmp, cap);
        if (n > 0 && res_id >= 6 && res_id <= 8)
            nat_exclude_roots(n64, (u32)n);     /* the MusyX banks: byte data of the sound code; the recorded session's members over their words leave the model */
        if (n > 0) nat_mem_write(n64, tmp, (u32)n);
        free(tmp);
        return n;
    }
    if (nat_res_offline_sink != NULL && dst != NULL) {      /* the block `dst` names (an object or an address token) takes the decoded bytes through the state */
        unsigned char *tmp = (unsigned char *)malloc(cap ? cap : 1);
        int n;

        if (tmp == NULL) return -1;
        n = nat_res_decode(res_id, method, tmp, cap);
        if (n > 0 && res_id >= 6 && res_id <= 8)
            nat_exclude_roots(nat_map_n64(dst), (u32)n);     /* the MusyX banks, as on the attached state */
        if (n > 0) nat_res_offline_sink(dst, tmp, (u32)n);
        free(tmp);
        return n;
    }
    return nat_res_decode(res_id, method, dst, cap);
}

/* Cartridge bytes into the game's block that `dst` names (the PI read of the loaders, boot_res_pi_read_n64 / boot_res_load_by_rom_n64): the block's bytes are the
 * memory view's once the native state is attached (a member or object that stands on part of the block takes its words), else the pointer is the mirror's. */
void nat_res_write(void *dst, const void *src, u32 n)
{
    if (!nat_is_attached() && nat_res_offline_sink != NULL)
        nat_res_offline_sink(dst, src, n);      /* the block `dst` names (an object or an address token) takes the bytes through the state */
    else if (!nat_is_attached())
        memcpy(dst, src, n);
    else
        nat_mem_write(nat_map_n64(dst), src, n);
}

/* the N64 address of the block `p` names, for the cartridge access log only (0 before the native state is attached: the log names no destination then) */
u32 nat_res_log_addr(const void *p)
{
    return p != NULL && nat_is_attached() ? nat_map_n64(p) : 0;
}
