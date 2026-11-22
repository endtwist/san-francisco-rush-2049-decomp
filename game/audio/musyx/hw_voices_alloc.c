/*
 * hw_voices_alloc — MusyX hardware layer: allocates the voice records and
 * the frame command buffers.
 *
 * Allocates `count` 104-byte voice records (0x80038294), each marked
 * inactive with the changed flag clear and bit index 255. Works out how many
 * 2576-byte command blocks a frame needs from the rate (frame length depends
 * on the 0x80038290 flag), allocates two such buffers (0x800382D8,
 * 0x800382DC) with their block counters cleared, and a 664-byte work area
 * (0x800382E4) that is zeroed and written back.
 *
 * ROM: 0x80011104 (840 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_voices_alloc(u16 count, u32 frequency);

void pp_hw_voices_alloc(u16 count, u32 frequency)
{
    u16 i;
    hw.voice_count = count;
    hw.voice_block = MX_PTR(AudioState, mx_alloc(hw.voice_count * 104u, 0));
    hw.voice_slots = hw.voice_block;
    hw.sfd_buffer_index = 0;
    for (i = 0; i < hw.voice_count; i++) {
        AudioState *voice = hw.voice_block + i;
        assert(voice == &audio_voices[i]);
        voice->active = 0;
        voice->changed = 0;
        voice->bit_index = 255;
    }
    if (hw.ai_ring_24 == 0) {
        hw.sfd_block_count = (u16)(pp_f2i_u32((((f32)frequency / 5.0e1f) / 192.0f) * unk_8002D8B8) + 1);
    } else {
        hw.sfd_block_count = (u16)(pp_f2i_u32((((f32)frequency / 25.0f) / 192.0f) * unk_8002D8BC) + 1);
    }
    hw.sfd_buffer0 = mx_alloc(hw.sfd_block_count * 2576u, 0);
    hw.sfd_buffer1 = mx_alloc(hw.sfd_block_count * 2576u, 0);
    hw.sfd_used1 = 0;
    hw.sfd_used0 = 0;
    hw.work_buffer = mx_alloc(664, 0);
    rom_bzero(hw.work_buffer, 664);   /* the work area is mixer scratch read from the image: zeroed there until the mixer takes AudioBlock.work as a native buffer */
}

PPRet pp_thunk_hw_voices_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voices_alloc((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voices_alloc = { "hw_voices_alloc", 0x80011104u, "ii", 'v', 32, pp_thunk_hw_voices_alloc, 'g' };
