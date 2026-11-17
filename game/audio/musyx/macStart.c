/*
 * macStart — MusyX: starts a SoundMacro on a newly allocated voice.
 *
 * `packed` holds the macro id in its top 16 bits and the priority and
 * voice-allocation arguments below that. Looks the macro up with
 * dataGetMacro() and allocates a voice with voiceAllocate(); both must
 * succeed, otherwise the result is 0xFFFFFFFF. The voice state is reset and
 * filled in: program counter at `offset` commands into the macro, key,
 * volume, pan, group, allocation, age 0x75300000 with speed 1024, and the
 * identifier (macro id << 16 | key << 8 | voice index). A key with bit 7 set
 * marks an external voice: it gets its own controller row (set 255, channel
 * = voice index), reset with inpResetMidiCtrl(); otherwise `channel` and
 * `set` are used. Returns a new public voice id from vidMakeNew() if `start`
 * is set, else the raw identifier.
 *
 * ROM: 0x80024988 (616 bytes)
 */
#include "pp_rt.h"

u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group);

u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group)
{
    {
        u32 program;
        u32 state;
        u32 macro;
        u32 external;
        u8 priority;
        s32 index;
        macro = packed >> 16;
        program = pp_call_i(0x80016C20u, "i", "dataGetMacro", 1, pp_ai((u16)macro));
        if (program != 0)
            {
                priority = (u8)(packed >> 8);
                external = (u32)(key & 128);
                index = (s32)pp_call_i(0x8001F13Cu, "iiii", "voiceAllocate", 4, pp_ai(priority), pp_ai((u8)packed), pp_ai(allocation), pp_ai((u8)(external ? 1 : 0)));
                if (index != -1)
                    {
                        state = 0x8004BEB8u + (u32)index * 416u;
                        pp_call_v(0x8001EB10u, "i", "vidRemoveVoiceReferences", 1, pp_ai(state));
                        pp_st_u32(state + 36 /*MacroState.flags24*/, (pp_ld_u32(state + 36 /*MacroState.flags24*/) & 16) | 2);
                        if ((u8)pp_call_i(0x8001467Cu, "i", "hwIsActive", 1, pp_ai((u32)index)))
                            pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 1);
                        pp_st_u32(state + 156 /*MacroState.deadline9C*/, 0);
                        if (external)
                            {
                                pp_st_u8(state + 76 /*MacroState.external4C*/, 1);
                                key = (u8)(key & 127);
                                pp_call_v(0x80020820u, "ii", "inpResetMidiCtrl", 2, pp_ai((u8)index), pp_ai(255));
                                pp_st_u8(state + 84 /*MacroState.channel54*/, (u8)index);
                                pp_st_u8(state + 85 /*MacroState.set55*/, 255);
                            }
                        else
                            {
                                pp_st_u8(state + 76 /*MacroState.external4C*/, 0);
                                pp_st_u8(state + 84 /*MacroState.channel54*/, channel);
                                pp_st_u8(state + 85 /*MacroState.set55*/, set);
                            }
                        pp_st_u16(state + 100 /*MacroState.macro64*/, (u16)macro);
                        pp_st_u16(state + 186 /*MacroState.allocationBA*/, allocation);
                        pp_st_u32(state + 40 /*MacroState.age28*/, 1966080000u);
                        pp_st_u16(state + 44 /*MacroState.ageSpeed2C*/, 1024);
                        pp_st_u32(state + 0 /*MacroState.start00*/, program);
                        pp_st_u32(state + 4 /*MacroState.current04*/, program + (u32)(s32)offset * 8u);
                        pp_st_u16(state + 78 /*MacroState.originalNote4E*/, key);
                        pp_st_u16(state + 80 /*MacroState.note50*/, key);
                        pp_st_u8(state + 192 /*MacroState.detuneC0*/, 0);
                        pp_st_u8(state + 82 /*MacroState.volume52*/, volume);
                        pp_st_u8(state + 83 /*MacroState.panning53*/, panning);
                        pp_st_u32(state + 8 /*MacroState.saved08*/, 0);
                        pp_st_u32(state + 16 /*MacroState.child10*/, 4294967295u);
                        pp_st_u32(state + 20 /*MacroState.parent14*/, 4294967295u);
                        pp_st_u8(state + 86 /*MacroState.section56*/, (u8)section);
                        pp_st_u8(state + 191 /*MacroState.groupBF*/, group);
                        pp_st_u32(state + 96 /*MacroState.identifier60*/, (macro << 16) | ((u32)key << 8) | (u32)index);
                        pp_call_v(0x8001EF8Cu, "ii", "voiceSetPriority", 2, pp_ai(state), pp_ai(priority));
                        if (start)
                            return pp_call_i(0x8001ECE0u, "i", "vidMakeNew", 1, pp_ai(state));
                        return pp_ld_u32(state + 96 /*MacroState.identifier60*/);
                    }
            }
        return 4294967295u;
    }
}

PPRet pp_thunk_macStart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_macStart(a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (u8)a[6].v.i, (u16)a[7].v.i, (u16)a[8].v.i, (u8)a[9].v.i, (u8)a[10].v.i);
    return r;
}
const PPPortInfo pp_info_macStart = { "macStart", 0x80024988u, "iiiiiiiiiii", 'i', 32, pp_thunk_macStart, 'g' };
