/*
 * musyx_hooks.h -- the service hooks of the hardware layer, as direct calls.
 *
 * snd_set_hooks copies the table at 0x8011EAAC (eight ROM function addresses, written by no code) to 0x80038000; every word has
 * exactly one static target (tools/native/dispatch_targets.tsv), so the hardware layer calls the target itself and the words
 * hw.alloc_fn, hw.free_fn, hw.addr_translate_fn, hw.dma_request_fn, hw.frame_callback_install_fn and hw.frame_callback_remove_fn
 * are no longer read:
 *   alloc      0x8010FC80  resource_alloc_init       free       0x8010FCC0  heap_free_locked_tail
 *   DMA list   0x8010FD1C  dma_list_start            translate  0x8010FD60  rom_addr_to_pi
 *   frame set  0x8010FC60  audio_frame_callback_set  frame clr  0x8010FC70  audio_frame_callback_clear
 * hw.frame_hook and hw.pre_frame_hook are written only with 0 (hw_frame_callback_install): their calls are gone.
 */
#ifndef MUSYX_HOOKS_H
#define MUSYX_HOOKS_H
#include "pp_rt.h"

u32 pp_resource_alloc_init(s32 size, s32 unused);
void heap_free_locked_tail(u32 address);
s32 pp_dma_list_start(const struct PiRequest *list, s32 count, OSMesgQueue *done);
s32 pp_rom_addr_to_pi(s32 address);
s32 pp_audio_frame_callback_set(s32 callback);
void pp_audio_frame_callback_clear(s32 callback);

/* a block of `size` bytes from the default heap (the hardware layer's allocation hook) */
static inline u32 mx_alloc(u32 size, u32 align) { return pp_resource_alloc_init((s32)size, (s32)align); }
/* frees a block the hook allocated */
static inline void mx_free(u32 address) { heap_free_locked_tail(address); }

#endif
