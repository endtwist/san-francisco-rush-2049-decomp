/*
 * audio_init — starts (or restarts) the audio system.
 *
 * Takes the voice count, the number of voices handed to the voice manager and a mode (a2 < 1: 0x80000 flags, else 0x10000). On the first call it makes
 * the audio message queue and starts two threads, the DMA thread (priority 10, ROM 0x8008AC74) and the audio thread (priority 9, ROM 0x8008AA40), resets
 * the race resource slots, loads and activates the three audio resources 6..8 (their data words go to 0x80152464, 0x801526D8 and 0x80152690), stores the
 * sample bank's cartridge offset (0x39B40) and installs the callback table. Then it either shuts down a running sound system (silence, wait until
 * idle, pop the four groups, quit) and re-initialises it with snd_reinit, or initialises it with sndInit and marks it initialised. Finally it pushes the
 * four sample groups of the song table (rows 12..15), sets the volumes and initialises the voices.
 *
 * Native: the flag and slot words are the model's (audio.initialized, music.song_handle, music_disabled, audio_groups_data / 80152690 / 801526D8, the
 * resource slots res_slots, song_table, sample_bank_rom_offset). The platform objects it creates are model roots: the audio queue
 * (unk_80152750), the DMA thread record (unk_80035260) and the audio thread record (unk_800350B0); the platform layer's osCreateMesgQueue /
 * osCreateThread / osStartThread take them by address (the kernel's objects) and the resource request is bsp_resource_request of the boot spine (direct call). The
 * sound API (pp_snd*), race_load_slots_reset, the slot and voice callees are direct calls (the resource words are mapped by mxr_ptr). The sample bank offset
 * is the SampleBank's rom_base (nl_samplebank.h); the group words are SampleSource words kept as the API takes them.
 *
 * ROM: 0x800A5D34 (352 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_queues.h"
#include "musyx/musyx_native.h"
s32 pp_sndInit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);
s32 pp_snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);
void pp_sndVolume(u8 channel, u16 duration, u8 mode);
void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
void pp_res_slot_activate(s32 index);
void pp_voices_init(s32 count);
void pp_sndSilence(void);
u8 pp_sndIsIdle(void);
s32 pp_sndPopGroup(void);
void pp_sndQuit(void);
void pp_snd_set_hooks(const u8 *callbacks);
s32 pp_sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources);
void race_load_slots_reset(void);   /* race/race_load_slots_reset.c */
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, Heap *arena);   /* boot/boot_spine.c: the resource request, the slot index */

void pp_audio_init(u32 a0, u32 a1, u32 a2);

void pp_dma_thread_main(void *arg);     /* memory/dma_thread_main.c */
void pp_audio_thread_main(void *arg);   /* audio_thread_main.c */

#define SOUND_HOOKS 0x8011EAACu              /* the callback table of the sound system (data segment) */
#define SAMPLE_BANK_ROM_OFFSET 0x39B40u
#define GROUP_ROWS 4
#define FIRST_GROUP_ROW 12                   /* the song table rows 12..15 name the sample groups */

void pp_audio_init(u32 a0, u32 a1, u32 a2)
{
    u32 flags;
    u32 k;
    u32 v;
    music_disabled = (s32)a2 < 1 ? 1 : 0;
    flags = music_disabled ? 0x80000u : 0x10000u;
    v = (u32)(s32)audio.initialized;
    if (v == 0) {
        u32 *destination[3];
        destination[0] = &audio_groups_data;
        destination[1] = &audio_and_road_data.audio_resources;
        destination[2] = &audio_records_data;
        nat_queue_create(NAT_Q_AUDIO_REPLY);
        osCreateThread(nat_thread(NAT_T_DMA), 3, pp_dma_thread_main, NULL, NULL, 10);
        osStartThread(nat_thread(NAT_T_DMA));
        osCreateThread(nat_thread(NAT_T_AUDIO), 9, pp_audio_thread_main, NULL, NULL, 9);
        osStartThread(nat_thread(NAT_T_AUDIO));
        race_load_slots_reset();
        for (k = 0; k < 3; k++) {
            s32 slot = bsp_resource_request(6 + k, 0, 0, 0, NULL);
            pp_res_slot_activate(slot);
            pp_res_debug_hook(slot, 0, 0);
            *destination[k] = NAT_AT(res_slots, slot).p0C;
        }
        sample_bank_rom_offset = SAMPLE_BANK_ROM_OFFSET;
        pp_snd_set_hooks(mxr_ptr(SOUND_HOOKS));
        v = (u32)(s32)audio.initialized;
    }
    if (v != 0) {
        pp_sndSilence();
        while (pp_sndIsIdle() == 0)
            pp_spin();                                   /* the original polls until the audio thread has idled every voice */
        for (k = 0; k != 4; k++)
            (void)pp_sndPopGroup();
        pp_sndQuit();
        pp_snd_reinit(0x5622, a0 & 0xFFu, a2 & 0xFFu, a1 & 0xFFu, 0, flags);
    } else {
        pp_sndInit(0x5622, a0 & 0xFFu, a2 & 0xFFu, a1 & 0xFFu, 0, flags);
        audio.initialized = 1;
    }
    for (k = 0; k < GROUP_ROWS; k++)
        (void)pp_sndPushGroup(mxr_ptr(audio_groups_data), song_table[FIRST_GROUP_ROW + k].group_id, sample_bank_rom_offset, mxr_ptr(audio_records_data), mxr_ptr(audio_and_road_data.audio_resources));
    pp_sndVolume(0x7F, 0, 0xFF);
    pp_sndMasterVolume(0x7F, 0, 1, 1);
    pp_voices_init(a1);
    music.song_handle = -1;
}

PPRet pp_thunk_audio_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_init(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_audio_init = { "audio_init", 0x800A5D34u, "iii", 'v', 32, pp_thunk_audio_init, 'o' };
