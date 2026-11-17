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
 * public id from seq_public_id_new().
 *
 * ROM: 0x800178B0 (1160 bytes)
 */
#include "pp_rt.h"

u32 pp_seqStartPlay(u32 bank_a, u32 bank_b, u32 program, u32 data, u32 options);

u32 pp_seqStartPlay(u32 bank_a, u32 bank_b, u32 program, u32 data, u32 options)
{
    {
        u32 context;
        u32 bank;
        u32 map;
        u32 offsets;
        u32 offset;
        s32 slot;
        s32 i;
        s32 pass;
        u8 index;
        context = 0x80043EB8u;
        for (slot = 0; slot < 8; slot++, ({ u32 _o = context; context += 4088u; _o; }))
            {
                if (pp_ld_u8(context + 4033 /*SequenceContext.available*/))
                    break;
            }
        if (slot != 8)
            {
                pp_st_u8(context + 4084 /*SequenceContext.pending*/, 0);
                pp_st_u32(context + 4 /*SequenceContext.bank_a*/, bank_a);
                pp_st_u32(context + 136 /*SequenceContext.bank_b*/, bank_b);
                pp_st_u32(context + 268 /*SequenceContext.data*/, data);
                pp_call_v(0x8001785Cu, "ii", "seq_program_map_build", 2, pp_ai(context + 8 /*SequenceContext.map_a*/), pp_ai(bank_a));
                pp_call_v(0x8001785Cu, "ii", "seq_program_map_build", 2, pp_ai(context + 140 /*SequenceContext.map_b*/), pp_ai(pp_ld_u32(context + 136 /*SequenceContext.bank_b*/)));
                pp_st_u8(context + 4036 /*SequenceContext.group*/, (u8)(slot + 23));
                for (i = 0; i < 64; i++)
                    pp_st_u8(context + 1320 /*SequenceContext.groups*/ + (u32)i * 1u, pp_ld_u8(context + 4036 /*SequenceContext.group*/));
                if (!options)
                    {
                        pp_st_u32(context + 272 /*SequenceContext.enabled*/ + 0 * 4u, pp_st_u32(context + 272 /*SequenceContext.enabled*/ + 1 * 4u, 4294967295u));
                        pp_st_u16(context + 4034 /*SequenceContext.speed*/, 256);
                    }
                else
                    {
                        if (pp_ld_u32(options + 0 /*SequenceOptions.flags*/) & 1)
                            {
                                pp_st_u32(context + 272 /*SequenceContext.enabled*/ + 0 * 4u, pp_ld_u32(options + 4 /*SequenceOptions.enabled*/ + 0 * 4u));
                                pp_st_u32(context + 272 /*SequenceContext.enabled*/ + 1 * 4u, pp_ld_u32(options + 4 /*SequenceOptions.enabled*/ + 1 * 4u));
                            }
                        else
                            pp_st_u32(context + 272 /*SequenceContext.enabled*/ + 0 * 4u, pp_st_u32(context + 272 /*SequenceContext.enabled*/ + 1 * 4u, 4294967295u));
                        if (pp_ld_u32(options + 0 /*SequenceOptions.flags*/) & 2)
                            pp_st_u16(context + 4034 /*SequenceContext.speed*/, pp_ld_u16(options + 12 /*SequenceOptions.speed*/));
                        else
                            pp_st_u16(context + 4034 /*SequenceContext.speed*/, 256);
                        if (pp_ld_u32(options + 0 /*SequenceOptions.flags*/) & 8)
                            {
                                for (i = 0; i < pp_ld_u8(options + 18 /*SequenceOptions.map_count*/); i++)
                                    {
                                        pp_st_u8(context + 1320 /*SequenceContext.groups*/ + pp_ld_u8(pp_ld_u32(options + 20 /*SequenceOptions.map*/) + (u32)i * 2u + 0 /*GroupMap.track*/) * 1u, pp_ld_u8(pp_ld_u32(options + 20 /*SequenceOptions.map*/) + (u32)i * 2u + 1 /*GroupMap.group*/));
                                        pp_call_v(0x8001C19Cu, "ii", "synthSetMusicVolumeType", 2, pp_ai(pp_ld_u8(pp_ld_u32(options + 20 /*SequenceOptions.map*/) + (u32)i * 2u + 1 /*GroupMap.group*/)), pp_ai(0));
                                    }
                            }
                        if (pp_ld_u32(options + 0 /*SequenceOptions.flags*/) & 4)
                            {
                                pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(pp_ld_u8(options + 16 /*SequenceOptions.volume*/)), pp_ai(pp_ld_u16(options + 14 /*SequenceOptions.fade_time*/)), pp_ai(pp_ld_u8(context + 4036 /*SequenceContext.group*/)), pp_ai(0), pp_ai(0));
                                for (i = 0; i < pp_ld_u8(options + 24 /*SequenceOptions.fade_count*/); i++)
                                    {
                                        pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(pp_ld_u8(options + 16 /*SequenceOptions.volume*/)), pp_ai(pp_ld_u16(options + 14 /*SequenceOptions.fade_time*/)), pp_ai(pp_ld_u8(pp_ld_u32(options + 28 /*SequenceOptions.fade_groups*/) + (u32)i * 1u)), pp_ai(0), pp_ai(0));
                                    }
                            }
                    }
                pp_st_u32(context + 292 /*SequenceContext.tempo*/, pp_ld_u32(data + 16 /*SequenceData.tempo*/));
                pp_call_v(0x80019A60u, "ii", "synthSetBpm", 2, pp_ai(pp_ld_u32(data + 16 /*SequenceData.tempo*/)), pp_ai((u8)slot));
                if (pp_ld_u32(data + 12 /*SequenceData.master_offset*/))
                    {
                        pp_st_u32(context + 3944 /*SequenceContext.master*/ + 0 /*SequenceStream.current*/, pp_st_u32(context + 3944 /*SequenceContext.master*/ + 4 /*SequenceStream.start*/, data + pp_ld_u32(data + 12 /*SequenceData.master_offset*/) * 1u));
                        pp_st_u32(context + 3944 /*SequenceContext.master*/ + 8 /*SequenceStream.time*/, pp_st_u32(context + 3944 /*SequenceContext.master*/ + 12 /*SequenceStream.offset*/, 0));
                    }
                else
                    pp_st_u32(context + 3944 /*SequenceContext.master*/ + 0 /*SequenceStream.current*/, 0);
                pp_st_u8(context + 4037 /*SequenceContext.state*/, 0);
                offsets = data + pp_ld_u32(data + 0 /*SequenceData.track_offsets*/) * 1u;
                for (i = 0; i < 64; i++)
                    {
                        pp_st_u8(0x8004F2B8u + (u32)i * 1u, 127);
                        pp_st_u32(context + 296 /*SequenceContext.streams*/ + (u32)i * 16u + 8 /*SequenceStream.time*/, pp_st_u32(context + 296 /*SequenceContext.streams*/ + (u32)i * 16u + 12 /*SequenceStream.offset*/, 0));
                        pp_st_u32(context + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 12 /*SequenceTrack.events*/, pp_st_u32(context + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 16 /*SequenceTrack.pitch*/, pp_st_u32(context + 1384 /*SequenceContext.tracks*/ + (u32)i * 40u + 20 /*SequenceTrack.modulation*/, 0)));
                        offset = pp_ld_u32(offsets + (u32)i * 4u);
                        if (offset)
                            pp_st_u32(context + 296 /*SequenceContext.streams*/ + (u32)i * 16u + 0 /*SequenceStream.current*/, pp_st_u32(context + 296 /*SequenceContext.streams*/ + (u32)i * 16u + 4 /*SequenceStream.start*/, data + offset * 1u));
                        else
                            pp_st_u32(context + 296 /*SequenceContext.streams*/ + (u32)i * 16u + 0 /*SequenceStream.current*/, pp_st_u32(context + 296 /*SequenceContext.streams*/ + (u32)i * 16u + 4 /*SequenceStream.start*/, 0));
                    }
                pp_st_u32(context + 3960 /*SequenceContext.note_head*/, pp_st_u32(context + 3964 /*SequenceContext.note_tail*/, 0));
                for (i = 0; i < 16; i++)
                    pp_call_v(0x80020820u, "ii", "inpResetMidiCtrl", 2, pp_ai((u8)i), pp_ai((u8)slot));
                for (i = 0; i < 16; i++)
                    pp_st_u32(context + 3968 /*SequenceContext.programs*/ + (u32)i * 4u, 4294967295u);
                bank = pp_ld_u32(context + 4 /*SequenceContext.bank_a*/);
                map = context + 8 /*SequenceContext.map_a*/;
                for (pass = 0; pass < 2; pass++)
                    {
                        for (i = 0; i < 128; i++)
                            {
                                index = pp_ld_u8(map + (u32)i * 1u);
                                if (index != 255 && pp_ld_u8(bank + index * 8u + 4 /*BankRecord.channel*/) != 255)
                                    {
                                        pp_st_u32(context + 3968 /*SequenceContext.programs*/ + pp_ld_u8(bank + index * 8u + 4 /*BankRecord.channel*/) * 4u, ((((u32)pp_ld_u8(bank + index * 8u + 0 /*BankRecord.identifier*/ + 0 * 1u) << 8) | pp_ld_u8(bank + index * 8u + 0 /*BankRecord.identifier*/ + 1 * 1u)) << 16) | pp_ld_u8(bank + index * 8u + 0 /*BankRecord.identifier*/ + 3 * 1u) | (u32)(pp_ld_u8(bank + index * 8u + 0 /*BankRecord.identifier*/ + 2 * 1u) << 8));
                                    }
                            }
                        bank = pp_ld_u32(context + 136 /*SequenceContext.bank_b*/);
                        map = context + 140 /*SequenceContext.map_b*/;
                    }
                if (program)
                    {
                        for (i = 0; i < 16; i++)
                            {
                                pp_call_v(0x80017720u, "iii", "seq_program_change", 3, pp_ai(context), pp_ai(pp_ld_u8(program + 4 /*Program.channels*/ + (u32)i * 8u + 0 /*ChannelSetup.program*/)), pp_ai((u8)i));
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(7), pp_ai((u8)i), pp_ai((u8)slot), pp_ai(pp_ld_u8(program + 4 /*Program.channels*/ + (u32)i * 8u + 1 /*ChannelSetup.volume*/)));
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(10), pp_ai((u8)i), pp_ai((u8)slot), pp_ai(pp_ld_u8(program + 4 /*Program.channels*/ + (u32)i * 8u + 2 /*ChannelSetup.pan*/)));
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(91), pp_ai((u8)i), pp_ai((u8)slot), pp_ai(pp_ld_u8(program + 4 /*Program.channels*/ + (u32)i * 8u + 3 /*ChannelSetup.reverb*/)));
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(93), pp_ai((u8)i), pp_ai((u8)slot), pp_ai(pp_ld_u8(program + 4 /*Program.channels*/ + (u32)i * 8u + 4 /*ChannelSetup.chorus*/)));
                            }
                    }
                pp_st_u16(context + 4038 /*SequenceContext.counter*/, 0);
                if (options)
                    {
                        if (!(pp_ld_u32(options + 0 /*SequenceOptions.flags*/) & 16))
                            pp_st_u8(context + 4032 /*SequenceContext.active*/, 1);
                    }
                else
                    pp_st_u8(context + 4032 /*SequenceContext.active*/, 1);
                offset = pp_call_i(0x800175B4u, "i", "seq_public_id_new", 1, pp_ai((u32)slot));
                pp_st_u8(context + 4033 /*SequenceContext.available*/, 0);
                return offset;
            }
        return 4294967295u;
    }
}

PPRet pp_thunk_seqStartPlay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seqStartPlay(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_seqStartPlay = { "seqStartPlay", 0x800178B0u, "iiiii", 'i', 32, pp_thunk_seqStartPlay, 'g' };
