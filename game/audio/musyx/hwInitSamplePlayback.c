/*
 * hwInitSamplePlayback — MusyX hardware layer: sets a voice up to play a
 * sample.
 *
 * Resets the voice (hw_voice_reset), optionally restores the default
 * envelope fields (both time words 0, scale 1.0, release count 20), then
 * copies the SampleInfo's data word, start offset, length, loop start,
 * loop length and format into the voice record. The tail length after the
 * loop is length - loop length - loop start, forced to 0 if it is under 10
 * or the sample does not loop. A sample whose source is not resident
 * (SampleSource kind other than SRC_RESIDENT: a bank sample or a stream)
 * sets the voice's flag bit 0 (the voice is fed from the cache).
 *
 * Native: the sample is the SampleInfo record the lookup filled (unk_80056208), the voice is a voice of audio_voices; whether the data
 * is resident is the kind of the SampleSource its word names (nl_samplebank.h), not a test of the word's top nibble. The voice keeps the data word
 * (AudioState.unk_2c): the serializer maps it byte for byte and the command builder (hw_voice_build_sfd) reads it.
 *
 * ROM: 0x800146B4 (488 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/loaders/nl_samplebank.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hw_voice_reset(u16 index, u16 flags);

void pp_hwInitSamplePlayback(u32 index, const unk_80056208_t *sample, u8 reset);

void pp_hwInitSamplePlayback(u32 index, const unk_80056208_t *sample, u8 reset)
{
    AudioState *voice;
    pp_hw_voice_reset((u16)index, 0);
    voice = MX_VOICE(index);
    if (reset) {
        voice->initial_count = 0;
        voice->decay_count = 0;
        voice->sustain = 1.0f;
        voice->release_count = 20;
    }
    voice->unk_2c = sample->data;
    voice->position = (f64)sample->offset;
    voice->current = voice->position14 = sample->offset;
    voice->length = sample->length;
    voice->loop_start = sample->loopstart;
    voice->loop_length = sample->looplength;
    voice->format = sample->format;
    if (voice->loop_length != 0) {
        voice->stop_loop = voice->length - voice->loop_length - voice->loop_start;
        if (voice->stop_loop < 10)
            voice->stop_loop = 0;
    } else {
        voice->stop_loop = 0;
    }
    if (nl_sample_source_from_word(&nl_sample_bank, sample->data).kind != SRC_RESIDENT)
        voice->flags |= 1;
}

PPRet pp_thunk_hwInitSamplePlayback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwInitSamplePlayback(a[0].v.i, (const unk_80056208_t *)nat_ptr(a[1].v.i), (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hwInitSamplePlayback = { "hwInitSamplePlayback", 0x800146B4u, "iii", 'v', 32, pp_thunk_hwInitSamplePlayback, 'g' };
