/*
 * music_start — starts song n through the MusyX sequencer.
 *
 * Takes the song number n (the second argument is unused). Does nothing while
 * the byte 0x80151960 is nonzero. Otherwise, when no song is playing (handle
 * 0x8011EAA0 is -1) or n differs from the current song (0x80151A6C), it
 * requests resource n + 10, activates its slot (kept in 0x80151AD4), pushes the
 * song's sound group with sndPushGroup and starts the sequence with
 * sndSeqPlayEx, storing the new handle and n. A song that is already playing
 * is left alone; the previous song is not stopped here.
 *
 * Native form: the song's group id is song_table[n].group_id (the table has 16 entries, the song numbers are below 12), the song table index is
 * bound-checked. The sample bank the group's samples are read from is the one audio_init opened (SampleBank, nl_samplebank.h); the callee
 * sndPushGroup still takes its cartridge offset as a word (audio_801525FC.sample_bank_rom_offset, the bank's rom_base), so that word is what is
 * passed until sndPushGroup converts and takes the handle.
 *
 * ROM: 0x800979A0 (292 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#include "audio/musyx/musyx_native.h"
#include "native/nat_seq.h"
s32 pp_sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources);
u32 pp_res_slot_data_get(s32 index);
void pp_res_slot_activate(s32 index);
s32 pp_sndSeqPlayEx(u16 group, u16 item, const u8 *stream, const SequenceOptions *options);

void pp_music_start(s32 arg0, s32 arg1);

void pp_music_start(s32 arg0, s32 arg1)
{
    (void)arg1;
    if (unk_80151960 == 0) {
        if (music.song_handle == -1 || arg0 != music_80151A6C.current_song) {
            u16 group;
            music_80151A6C.resource_slot = res_request(arg0 + 10, 0, 0, 0, 0);
            pp_res_slot_activate(music_80151A6C.resource_slot);
            unk_80151ADC = pp_res_slot_data_get(music_80151A6C.resource_slot);
            group = song_table[NAT_IDX(arg0, 16)].group_id;
            (void)pp_sndPushGroup(mxr_ptr(unk_80152464), group, audio_801525FC.sample_bank_rom_offset, mxr_ptr(unk_80152690), mxr_ptr(unk_801526D8.unk_0));
            music.song_handle = pp_sndSeqPlayEx(group, (u16)arg0, mxr_ptr(unk_80151ADC), NULL);
            music_80151A6C.current_song = arg0;
        }
    }
}

PPRet pp_thunk_music_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_start((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_music_start = { "music_start", 0x800979A0u, "ii", 'v', 32, pp_thunk_music_start, 'g' };
