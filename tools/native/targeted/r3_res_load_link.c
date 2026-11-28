/*
 * tools/native/targeted/r3_res_load_link.c -- diffcheck link glue for res_load (round 3, U2-types-model).
 *
 * The native res_load calls res_block_fill in its end-state branch (game/native/res_fill.c), which decodes with host_lzss_decompress and
 * host_inflate_decompress (game/native/host.c: the platform layer, which cannot be linked next to the harness's host core). Under the harness
 * the branch is not run (the recorded callee calls are), so the codecs only have to exist: link this file with
 * `diffcheck --extra game/native/res_fill.c --extra tools/native/targeted/r3_res_load_link.c`. Never part of game/.
 */
#include <stddef.h>
#include <stdint.h>

int32_t host_inflate_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap) { (void)src; (void)srclen; (void)dst; (void)dstcap; return -1; }
int32_t host_lzss_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap) { (void)src; (void)srclen; (void)dst; (void)dstcap; return -1; }
