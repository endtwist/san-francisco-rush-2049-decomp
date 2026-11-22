/*
 * seqStartPlay — MusyX sequencer: starts a sequence on a free instance.
 *
 * Takes the first free of the 8 instance contexts (returns 0xFFFFFFFF if
 * none) and sets up its two instrument banks and their program maps, a
 * volume group (slot + 23) and the 64 per-track group map. The options
 * record (may be null) can supply a track mask (flag 1), speed (flag 2), a
 * volume fade (flag 4), a track-to-group map (flag 8) and a start-paused
 * request (flag 16); the defaults are all tracks on and speed 256. It then
 * sets the tempo (synthSetBpm), the master track and the 64 track streams
 * from the sequence data's offset tables, empties the note lists, resets the
 * 16 channels' controllers, builds the channel program table from the banks
 * and applies the program's per-channel program, volume, pan, reverb and
 * chorus. Unless started paused the instance is made active. Returns the new
 * public id from pp_seq_public_id_new().
 *
 * ROM: 0x800178B0 (1160 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "native/nat_seq.h"
#include "rom_calls.h"
void pp_seq_program_map_build(u8 *map, const u8 *record);
void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);
void pp_synthSetMusicVolumeType(u8 channel, u8 value);
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);
void pp_seq_program_change(SequenceContext *context, u8 program, u8 channel);
void pp_inpResetMidiCtrl(u8 channel, u8 set);
void pp_synthSetBpm(u32 value, u8 index);
u32 pp_seq_public_id_new(u32 slot);

u32 pp_seqStartPlay(const u8 *bank_a, const u8 *bank_b, const u8 *program, const u8 *data, const SequenceOptions *options);

/* seqStartPlay @ 0x800178B0. bank_a / bank_b are the 8-byte bank records of the sound group (identifier bytes at +0, program channel at +4,
 * key at +5), program the 132-byte program record (the 16 channel setups from +4), data the song (big-endian: track offsets at +0, master
 * offset at +12, tempo at +16); the context keeps pointers into them. */
u32 pp_seqStartPlay(const u8 *bank_a, const u8 *bank_b, const u8 *program, const u8 *data, const SequenceOptions *options)
{
    SequenceContext *context;
    const u8 *bank;
    const u8 *map;
    const u8 *offsets;
    u32 offset;
    s32 slot;
    s32 i;
    s32 pass;
    u8 index;
    for (slot = 0; slot < 8; slot++) {
        if (seq_contexts[slot].inactiveFC1)
            break;
    }
    if (slot == 8)
        return 4294967295u;
    context = &seq_contexts[slot];
    context->request_pending = 0;
    context->bank_a = (void *)bank_a;
    context->bank_b = (void *)bank_b;
    context->sequence_data = (void *)data;
    pp_seq_program_map_build(context->map_a, bank_a);
    pp_seq_program_map_build(context->map_b, context->bank_b);
    context->channelFC4 = (u8)(slot + 23);
    for (i = 0; i < 64; i++)
        context->channels528[i] = context->channelFC4;
    if (!options) {
        context->enabled = context->second114 = 4294967295u;
        context->speed = 256;
    } else {
        if (options->flags & 1) {
            context->enabled = options->enabled[0];
            context->second114 = options->enabled[1];
        } else {
            context->enabled = context->second114 = 4294967295u;
        }
        if (options->flags & 2)
            context->speed = options->speed;
        else
            context->speed = 256;
        if (options->flags & 8) {
            for (i = 0; i < options->map_count; i++) {
                NAT_AT(context->channels528, options->map[i * 2 + 0]) = options->map[i * 2 + 1];
                pp_synthSetMusicVolumeType(options->map[i * 2 + 1], 0);
            }
        }
        if (options->flags & 4) {
            pp_synthVolume(options->volume, options->fade_time, context->channelFC4, 0, 0);
            for (i = 0; i < options->fade_count; i++)
                pp_synthVolume(options->volume, options->fade_time, options->fade_groups[i], 0, 0);
        }
    }
    context->rate124 = mxr_be32(data + 16);
    pp_synthSetBpm(mxr_be32(data + 16), (u8)slot);
    if (mxr_be32(data + 12)) {
        context->timingStartF68 = context->currentF6C = (void *)(data + mxr_be32(data + 12));
        context->lowF70 = context->highF74 = 0;
    } else {
        context->timingStartF68 = NULL;
    }
    context->state = 0;
    offsets = data + mxr_be32(data + 0);
    for (i = 0; i < 64; i++) {
        NAT_AT(arr_8004F2B8, i) = 127;
        context->list_fraction[i] = context->list_time[i] = 0;
        context->track_events[i] = context->track_pitch_stream[i] = context->track_mod_stream[i] = NULL;
        offset = mxr_be32(offsets + i * 4u);
        if (offset)
            context->list_start[i] = context->list_cursor[i] = (void *)(data + offset);
        else
            context->list_start[i] = context->list_cursor[i] = NULL;
    }
    context->note_head = context->note_tail = NULL;
    for (i = 0; i < 16; i++)
        pp_inpResetMidiCtrl((u8)i, (u8)slot);
    for (i = 0; i < 16; i++)
        context->programs[i] = 4294967295u;
    bank = bank_a;
    map = context->map_a;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < 128; i++) {
            index = map[i];
            if (index != 255 && bank[index * 8u + 4] != 255) {
                NAT_AT(context->programs, bank[index * 8u + 4]) = ((((u32)bank[index * 8u + 0] << 8) | bank[index * 8u + 1]) << 16) | bank[index * 8u + 3] | (u32)(bank[index * 8u + 2] << 8);
            }
        }
        bank = (const u8 *)context->bank_b;
        map = context->map_b;
    }
    if (program) {
        for (i = 0; i < 16; i++) {
            pp_seq_program_change(context, program[4 + i * 8u + 0], (u8)i);
            pp_inpSetMidiCtrl(7, (u8)i, (u8)slot, program[4 + i * 8u + 1]);
            pp_inpSetMidiCtrl(10, (u8)i, (u8)slot, program[4 + i * 8u + 2]);
            pp_inpSetMidiCtrl(91, (u8)i, (u8)slot, program[4 + i * 8u + 3]);
            pp_inpSetMidiCtrl(93, (u8)i, (u8)slot, program[4 + i * 8u + 4]);
        }
    }
    context->loop_count = 0;
    if (options) {
        if (!(options->flags & 16))
            context->activeFC0 = 1;
    } else {
        context->activeFC0 = 1;
    }
    offset = pp_seq_public_id_new(slot);
    context->inactiveFC1 = 0;
    return offset;
}

PPRet pp_thunk_seqStartPlay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seqStartPlay(mxr_ptr(a[0].v.i), mxr_ptr(a[1].v.i), mxr_ptr(a[2].v.i), mxr_ptr(a[3].v.i), nat_seq_options_view(a[4].v.i));
    return r;
}
const PPPortInfo pp_info_seqStartPlay = { "seqStartPlay", 0x800178B0u, "iiiii", 'i', 32, pp_thunk_seqStartPlay, 'g' };
