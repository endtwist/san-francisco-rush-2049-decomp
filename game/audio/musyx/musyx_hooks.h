/*
 * musyx_hooks.h -- the service hooks of the hardware layer, as direct calls.
 *
 * snd_set_hooks copies a table of eight function addresses (written by no code) into the hardware state; every word has
 * exactly one static target (tools/native/dispatch_targets.tsv), so the hardware layer calls the target itself and the words
 * hw.alloc_fn, hw.free_fn, hw.addr_translate_fn, hw.dma_request_fn, hw.frame_callback_install_fn and hw.frame_callback_remove_fn
 * are no longer read:
 *   alloc      resource_alloc_init       free       heap_free_locked_tail
 *   DMA list   dma_list_start            translate  rom_addr_to_pi
 *   frame set  audio_frame_callback_set  frame clr  audio_frame_callback_clear
 * hw.frame_hook and hw.pre_frame_hook are written only with 0 (hw_frame_callback_install): their calls are gone.
 */
#ifndef MUSYX_HOOKS_H
#define MUSYX_HOOKS_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"

void *pp_resource_alloc_init(s32 size, s32 unused);
void heap_free_locked_tail(void *payload);
s32 pp_dma_list_start(const struct PiRequest *list, s32 count, OSMesgQueue *done);
s32 pp_rom_addr_to_pi(s32 address);
s32 pp_audio_frame_callback_set(AudioFrameFn callback);
void pp_audio_frame_callback_clear(AudioFrameFn callback);

/* a block of `size` bytes from the default heap (the hardware layer's allocation hook): its payload */
static inline void *mx_alloc(u32 size, u32 align) { return pp_resource_alloc_init((s32)size, (s32)align); }
/* `count` contiguous zeroed records of struct `sid` (N64 stride `stride`) in a block from the default heap, locked as the hook locks it
 * (resource_alloc_init: heap_alloc, then heap_block_use_count_adjust(block, 0)): record k is ((T *)p)[k] */
void heap_block_use_count_adjust(void *payload, s32 decrement);
static inline void *mx_alloc_records(s32 sid, u32 count, u32 stride)
{
    void *payload = nat_heap_alloc_records(NULL, sid, count, stride);

    heap_block_use_count_adjust(payload, 0);
    return payload;
}
#define MX_ALLOC_RECORDS(Type, count, stride) ((Type *)mx_alloc_records(NAT_SID_##Type, (u32)(count), (stride)))
/* frees a block the hook allocated, by its payload pointer */
static inline void mx_free(void *payload) { heap_free_locked_tail(payload); }
/* frees the heap block of a record array (`records`, its record 0) and returns what the original's pointer word holds afterwards: the address of the
 * freed block, its first arena byte (the records end with the free). In the caller's unit, as the free hook call the original makes there. */
static inline void *mx_free_records(void *records)
{
    void *stale = records != NULL ? nat_heap_place_at(records, 0) : NULL;

    mx_free(records);
    return stale;
}

#endif
