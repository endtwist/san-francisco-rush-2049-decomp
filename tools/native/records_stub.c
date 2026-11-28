/* tools/native/records_stub.c -- the production units the record codec (game/native/records.c) reaches that a standalone test of the serializer
 * does not link: the GPU boundary's named origins (game/native/res_typed.c), the frame output bytes (app.c)
 * and the heap lock of game/memory/heap_alloc*.c (one thread: nothing to wait for). Weak: a test that links the real unit gets it. No resource, frame block or heap exists where these answer. */
#include "native/gbi.h"
#include "native/app.h"
#include "native/heap.h"

__attribute__((weak)) int gfx_origin_of(const void *p, u32 *word) { (void)p; (void)word; return 0; }
__attribute__((weak)) void *gfx_object_at(u32 word) { (void)word; return 0; }
__attribute__((weak)) void gfx_resource_bytes(u32 phys, u8 *dst, u32 n) { (void)phys; for (u32 i = 0; i < n; i++) dst[i] = 0; }
__attribute__((weak)) void gfx_frame_bytes(uint32_t phys, uint8_t *dst, uint32_t n) { (void)phys; for (u32 i = 0; i < n; i++) dst[i] = 0; }
#include "native/mutex_ids.h"
__attribute__((weak)) void mutex_take(MutexId id) { (void)id; }
__attribute__((weak)) void mutex_give(MutexId id) { (void)id; }
