/*
 * hw_init_common — MusyX hardware layer: setup shared by hwInit() and
 * hw_reinit().
 *
 * Limits the voice count to 32, clears the task-pending flag (0x800382CD),
 * allocates the voices, the DMA request list and caches and the delay
 * buffer, and installs the frame callback. The number of 192-frame subframes
 * per video frame (rate / 60 / 192, rounded) goes to 0x800382A4 (and its
 * countdown copy 0x800382A0); 0x8004F808 gets that times 192. The
 * configuration block at 0x8004F810 is filled with the rate, 16 bits per
 * sample, mode 1 and a copied text string.
 *
 * ROM: 0x80014198 (476 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hw_frame_callback_install(void);
void pp_hw_delay_alloc(u32 rate, u16 duration);
void pp_hw_voices_alloc(u16 count, u32 frequency);
void pp_hw_dma_init(u16 count, u32 frequency, u8 mode);

void pp_hw_init_common(const u32 *frequency, u16 count, u16 size, u8 mode);

void pp_hw_init_common(const u32 *frequency, u16 count, u16 size, u8 mode)
{
    u8 i;
    f32 frame_samples;
    if (count > 32) {
        count = 32;
    }
    hw.task_pending = 0;
    pp_hw_voices_alloc(count, *frequency);
    pp_hw_dma_init(count, *frequency, mode);
    pp_hw_delay_alloc(*frequency, size);
    pp_hw_frame_callback_install();
    frame_samples = (f32)*frequency / 6.0e1f;
    hw.subframes_per_frame = pp_f2i_u32(frame_samples / 192.0f + 0.5f);
    hw.subframes_left = hw.subframes_per_frame;
    synth.frame_samples = hw.subframes_per_frame * 192;
    unk_8004F810 = *frequency;
    unk_8004F815 = 16;
    unk_8004F814 = 1;
    for (i = 0; arr_8002D890[i] != 0; i++) {
        MX_CHECK(i, unk_8004F916);
        unk_8004F916[i] = arr_8002D8A4[i];
    }
    MX_CHECK(i, unk_8004F916);
    unk_8004F916[i] = 0;
}

PPRet pp_thunk_hw_init_common(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* frequency is the address of a word of the caller's emulated frame */
    pp_hw_init_common((const u32 *)nat_ptr(a[0].v.i), (u16)a[1].v.i, (u16)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hw_init_common = { "hw_init_common", 0x80014198u, "iiii", 'v', 32, pp_thunk_hw_init_common, 'g' };
