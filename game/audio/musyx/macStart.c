/*
 * macStart — MusyX: starts a SoundMacro on a newly allocated voice.
 *
 * `packed` holds the macro id in its top 16 bits and the priority and
 * voice-allocation arguments below that. Looks the macro up with
 * pp_dataGetMacro() and allocates a voice with voiceAllocate(); both must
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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_vidRemoveVoiceReferences(VoiceState *state);
u32 pp_vidMakeNew(VoiceState *state);
void pp_voiceSetPriority(VoiceState *state, u8 channel);
void pp_inpResetMidiCtrl(u8 channel, u8 set);
u8 pp_hwIsActive(s32 index);
s32 pp_voiceAllocate(u32 a0, u32 a1, u32 a2, u32 a3);
u32 pp_dataGetMacro(u16 key);

u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group);

/* macStart @ 0x80024988. The program is the address word of the macro's command array in the loaded sound data (the voice keeps it in
 * command00 / current04 as such: the commands are resource bytes the model has no typed array for). */
u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group)
{
    u32 program;
    VoiceState *state;
    u32 macro;
    u32 external;
    u8 priority;
    s32 index;
    macro = packed >> 16;
    program = pp_dataGetMacro((u16)macro);
    if (program != 0) {
        priority = (u8)(packed >> 8);
        external = (u32)(key & 128);
        index = pp_voiceAllocate(priority, (u8)packed, allocation, (u8)(external ? 1 : 0));
        if (index != -1) {
            state = &NAT_AT(synth_voice_table, index);
            pp_vidRemoveVoiceReferences(state);
            state->flags = (state->flags & 16) | 2;
            if ((u8)pp_hwIsActive(index))
                state->flags |= 1;
            state->deadline9C = 0;
            if (external) {
                state->external4C = 1;
                key = (u8)(key & 127);
                pp_inpResetMidiCtrl((u8)index, 255);
                state->channel54 = (u8)index;
                state->channel55 = 255;
            } else {
                state->external4C = 0;
                state->channel54 = channel;
                state->channel55 = set;
            }
            state->macro64 = (u16)macro;
            state->allocationBA = allocation;
            state->age28 = 1966080000u;
            state->ageSpeed2C = 1024;
            state->command00 = program;
            state->current04 = program + (u32)(s32)offset * 8u;
            state->base_key = key;
            state->key = key;
            state->cents = 0;
            state->volume52 = volume;
            state->panning53 = panning;
            state->saved08 = 0;
            state->next_identifier = 4294967295u;
            state->parent_identifier = 4294967295u;
            state->section56 = (u8)section;
            state->groupBF = group;
            state->identifier = (macro << 16) | ((u32)key << 8) | (u32)index;
            pp_voiceSetPriority(state, priority);
            if (start)
                return pp_vidMakeNew(state);
            return state->identifier;
        }
    }
    return 4294967295u;
}

PPRet pp_thunk_macStart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_macStart(a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (u8)a[6].v.i, (u16)a[7].v.i, (u16)a[8].v.i, (u8)a[9].v.i, (u8)a[10].v.i);
    return r;
}
const PPPortInfo pp_info_macStart = { "macStart", 0x80024988u, "iiiiiiiiiii", 'i', 32, pp_thunk_macStart, 'g' };
