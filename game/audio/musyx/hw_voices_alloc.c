/*
 * hw_voices_alloc — MusyX hardware layer: allocates the voice records and
 * the frame command buffers.
 *
 * Allocates `count` AudioState voice records (hw.voice_slots), each marked
 * inactive with the changed flag clear and bit index 255. Works out how many
 * command blocks a frame needs from the rate (frame length depends
 * on the hw.ai_ring_24 flag), allocates two such buffers (hw.sfd_buffer0,
 * hw.sfd_buffer1) with their block counters cleared, and a work area
 * (hw.work_buffer) that is zeroed and written back.
 *
 * ROM: 0x80011104 (840 bytes)
 * The allocation is resource_alloc_init (the service hook: musyx_hooks.h).
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "musyx.h"

void pp_shim_bzero(u32 p, s32 n);   /* runtime/pp_rt.c: bzero by address */


u32 hw_voice_heap_block;   /* the heap block of the voice records (hw_voices_free frees it) */

void hw_voices_alloc(u16 count, u32 frequency)
{
    u16 i;
    hw.voice_count = count;
    MX_CHECK_COUNT(hw.voice_count, ((AudioVoiceBlock *)0)->voice);
    hw_voice_heap_block = mx_alloc(hw.voice_count * 104u, 0);
    hw.voice_block = ((AudioVoiceBlock *)nat_obj_reuse_bytes(NAT_SID_AudioVoiceBlock, hw_voice_heap_block, hw.voice_count * 104u))->voice;   /* voice[0 .. count) at the block, the fields not set below as the block's bytes */
    hw.voice_slots = hw.voice_block;
    hw.sfd_buffer_index = 0;
    for (i = 0; i < hw.voice_count; i++) {
        AudioState *voice = hw.voice_block + i;
        voice->active = 0;
        voice->changed = 0;
        voice->bit_index = 255;
    }
    if (hw.ai_ring_24 == 0) {
        hw.sfd_block_count = (u16)(pp_f2i_u32((((f32)frequency / 5.0e1f) / 192.0f) * sfd_scale_50hz) + 1);
    } else {
        hw.sfd_block_count = (u16)(pp_f2i_u32((((f32)frequency / 25.0f) / 192.0f) * sfd_scale_25hz) + 1);
    }
    hw.sfd_buffer0 = mx_alloc(hw.sfd_block_count * 2576u, 0);
    hw.sfd_buffer1 = mx_alloc(hw.sfd_block_count * 2576u, 0);
    hw.sfd_used1 = 0;
    hw.sfd_used0 = 0;
    hw.work_buffer = mx_alloc(664, 0);
    pp_shim_bzero(hw.work_buffer, 664);   /* the work area is mixer scratch read from the image: zeroed there until the mixer takes AudioBlock.work as a native buffer */
}
