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
#include "state.h"
#include "rom_calls.h"

void pp_hw_init_common(u32 frequency, u16 count, u16 size, u8 mode);

void pp_hw_init_common(u32 frequency, u16 count, u16 size, u8 mode)
{
    {
        u8 i;
        f32 frame_samples;
        if (count > 32)
            {
                count = 32;
            }
        ST(g_hw.task_pending, 0);
        hw_voices_alloc(count, pp_ld_u32(frequency));
        hw_dma_init(count, pp_ld_u32(frequency), mode);
        hw_delay_alloc(pp_ld_u32(frequency), size);
        hw_frame_callback_install();
        frame_samples = (f32)pp_ld_u32(frequency) / 6.0e1f;
        ST(g_hw.subframes_per_frame, pp_f2i_u32(frame_samples / 192.0f + 0.5f));
        ST(g_hw.subframes_left, LD(g_hw.subframes_per_frame));
        pp_st_u32(0x8004F808u, LD(g_hw.subframes_per_frame) * 192);
        pp_st_u32(0x8004F810u + 0 /*AudioConfiguration.frequency*/, pp_ld_u32(frequency));
        pp_st_u8(0x8004F810u + 5 /*AudioConfiguration.sample_bits*/, 16);
        pp_st_u8(0x8004F810u + 4 /*AudioConfiguration.mode*/, 1);
        for (i = 0; pp_ld_s8(0x8002D890u + i * 1u) != 0; i++)
            {
                pp_st_s8(0x8004F810u + 262 /*AudioConfiguration.text*/ + i * 1u, pp_ld_s8(0x8002D8A4u + i * 1u));
            }
        pp_st_s8(0x8004F810u + 262 /*AudioConfiguration.text*/ + i * 1u, 0);
    }
}

PPRet pp_thunk_hw_init_common(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_init_common(a[0].v.i, (u16)a[1].v.i, (u16)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hw_init_common = { "hw_init_common", 0x80014198u, "iiii", 'v', 32, pp_thunk_hw_init_common, 'g' };
