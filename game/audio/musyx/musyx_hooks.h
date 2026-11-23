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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u32 pp_resource_alloc_init(s32 size, s32 unused);
void heap_free_locked_tail(void *payload);
s32 pp_dma_list_start(const struct PiRequest *list, s32 count, OSMesgQueue *done);
s32 pp_rom_addr_to_pi(s32 address);
s32 pp_audio_frame_callback_set(s32 callback);
void pp_audio_frame_callback_clear(s32 callback);

/* the value of the audio frame callback slot (cb_frame) while snd_audio_frame is the installed callback */
#define SND_AUDIO_FRAME_CALLBACK 0x80013DECu

/* a block of `size` bytes from the default heap (the hardware layer's allocation hook) */
static inline u32 mx_alloc(u32 size, u32 align) { return pp_resource_alloc_init((s32)size, (s32)align); }
/* frees a block the hook allocated, by its payload pointer */
static inline void mx_free(void *payload) { heap_free_locked_tail(payload); }
/* frees a block whose address a state word holds (the words mx_alloc results are stored in) */
static inline void mx_free_word(u32 address) { mx_free(nat_map_host(address)); }

#endif
