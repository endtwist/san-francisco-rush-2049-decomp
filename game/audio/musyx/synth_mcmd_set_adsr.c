/*
 * synth_mcmd_set_adsr — SoundMacro command 0x0C (SETADSR): loads an
 * envelope.
 *
 * Fetches the curve named in the command (pp_dataGetCurve()), byte-swaps its
 * four u16 fields (attack, decay, sustain, release), hands them to
 * hwSetADSR() for the voice's hardware voice and sets flag 0x200. Does
 * nothing if the curve is missing.
 *
 * ROM: 0x80022F24 (232 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "../nat_frame.h"
#include "rom_calls.h"
u32 pp_dataGetCurve(u16 key);

u8 pp_synth_mcmd_set_adsr(VoiceState *state, cmd_t *command);

/* The curve is little-endian data inside a big-endian file: each of its four halfwords is byte swapped. The envelope record
 * (attack, decay, sustain, release as u16) is handed to hwSetADSR (not converted yet) through the frame slot of the unconverted
 * port (8 bytes, two words). */
u8 pp_synth_mcmd_set_adsr(VoiceState *state, cmd_t *command)
{
    u32 curve;
    heap_80097798_12544 *table;
    u16 attack;
    u16 decay;
    u16 sustain;
    u16 release;
    curve = pp_dataGetCurve((u16)(command->unk_0 >> 8));
    if (curve != 0) {
        table = (heap_80097798_12544 *)nat_obj_at(NAT_SID_heap_80097798_12544, curve);
        attack = (u16)((table->attack >> 8) | (table->attack << 8));
        decay = (u16)((table->decay >> 8) | (table->decay << 8));
        sustain = (u16)((table->id >> 8) | (table->id << 8));
        release = (u16)((table->release >> 8) | (table->release << 8));
        *NAT_FRAME_SLOT(8, 0) = ((u32)attack << 16) | decay;
        *NAT_FRAME_SLOT(8, 4) = ((u32)sustain << 16) | release;
        hwSetADSR(state->identifier & 255, nat_map_n64(NAT_FRAME_SLOT(8, 0)));
        state->flags |= 512;
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_set_adsr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_adsr((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_adsr = { "synth_mcmd_set_adsr", 0x80022F24u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_adsr, 'g' };
