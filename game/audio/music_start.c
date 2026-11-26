/*
 * music_start — starts song n through the MusyX sequencer.
 *
 * Takes the song number n (the second argument is unused). Does nothing while music_disabled is nonzero. Otherwise, when no song is playing
 * (music.song_handle is -1) or n differs from music_state.current_song, it requests resource n + 10, activates its slot (kept in
 * music_state.resource_slot), pushes the song's sound group with sndPushGroup and starts the sequence with sndSeqPlayEx, storing the new handle
 * and n. A song that is already playing is left alone; the previous song is not stopped here.
 *
 * The song's group id is song_table[n].group_id (the table has 16 entries; the song numbers are below 12). sndPushGroup takes the cartridge
 * offset of the sample bank as a word (sample_bank_rom_offset, the bank's rom_base). The song data is the block of the resource slot
 * (res_slot_data_get); the model keeps the slot's address word of it in music_song_data. The group, record and resource
 * blocks are the ones audio_init kept in their words.
 *
 * ROM: 0x800979A0 (292 bytes)
 */
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_seq.h"
s32 pp_sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources);
void *pp_res_slot_data_get(s32 index);
void pp_res_slot_activate(s32 index);
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, void *arena);   /* boot/boot_res: the resource request */
s32 pp_sndSeqPlayEx(u16 group, u16 item, const u8 *stream, const SequenceOptions *options);

void pp_music_start(s32 arg0, s32 arg1)
{
    (void)arg1;
    if (music_disabled == 0) {
        if (music.song_handle == -1 || arg0 != music_state.current_song) {
            u16 group;
            const u8 *song;
            music_state.resource_slot = bsp_resource_request((u32)(arg0 + 10), 0, 0, 0, 0);
            pp_res_slot_activate(music_state.resource_slot);
            song = (const u8 *)pp_res_slot_data_get(music_state.resource_slot);
            music_song_data = NAT_AT(res_slots, music_state.resource_slot).p0C;   /* the model's address word of the same block */
            group = song_table[NAT_IDX(arg0, 16)].group_id;
            (void)pp_sndPushGroup((const u8 *)nat_map_host(audio_groups_data), group, sample_bank_rom_offset, (const u8 *)nat_map_host(audio_records_data),
                                  (const u8 *)nat_map_host(audio_and_road_data.audio_resources));
            music.song_handle = pp_sndSeqPlayEx(group, (u16)arg0, song, NULL);
            music_state.current_song = arg0;
        }
    }
}
