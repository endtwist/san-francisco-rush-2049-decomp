/*
 * hw_init_common — MusyX hardware layer: setup shared by hwInit and
 * hw_reinit.
 *
 * Limits the voice count to 32, clears the task-pending flag (hw.task_pending),
 * allocates the voices, the DMA request list and caches and the delay
 * buffer, and installs the frame callback. The number of 192-frame subframes
 * per video frame (rate / 60 / 192, rounded) goes to hw.subframes_per_frame (and its
 * countdown copy hw.subframes_left); synth.frame_samples gets that times 192. The
 * configuration block (audio_configuration) is filled with the rate, 16 bits per
 * sample, mode 1 and a copied text string.
 *
 * ROM: 0x80014198 (476 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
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
    audio_configuration.frequency = *frequency;
    audio_configuration.sample_bits = 16;
    audio_configuration.mode = 1;
    for (i = 0; audio_text_probe[i] != 0; i++) {
        MX_CHECK(i, audio_configuration.text);
        audio_configuration.text[i] = audio_text[i];
    }
    MX_CHECK(i, audio_configuration.text);
    audio_configuration.text[i] = 0;
}
