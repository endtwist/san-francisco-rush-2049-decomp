/*
 * synthStartSound — MusyX: starts a sound by id.
 *
 * The top two bits of the id in `packed` choose the kind: a SoundMacro (0),
 * a keymap (0x4000) or a layer (0x8000). The priority byte in `packed` is
 * shifted by `priorityOffset` and clamped. A macro first tries to reuse a
 * voice with synth_legato_try() and otherwise starts with macStart(). A
 * keymap looks up the entry for the key, transposes the note, adjusts pan
 * (an entry with bit 7 set in its pan byte forces 128) and priority, and
 * starts what it names, a macro or a layer. A layer starts with
 * synth_layer_start(). Returns the voice id, or 0xFFFFFFFF.
 *
 * ROM: 0x8001A270 (872 bytes)
 */
#include "pp_rt.h"

u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset);

u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset)
{
    {
        u16 id;
        u32 keymap;
        u32 result;
        s32 priority;
        s32 pan;
        s32 note;
        u8 index;
        id = (u16)(packed >> 16);
        priority = (s32)((packed >> 8) & 255) + priorityOffset;
        priority = priority < 0 ? 0 : (priority > 255 ? 255 : priority);
        packed = (packed & 4294902015u) | ((u32)priority << 8);
        switch (id & 49152)
            {
                case 0:
                    result = pp_call_i(0x80019ED0u, "iii", "synth_legato_try", 3, pp_ai(key), pp_ai(channel), pp_ai(set));
                if (result != 4294967295u)
                    return result;
                return pp_call_i(0x80024988u, "iiiiiiiiiii", "macStart", 11, pp_ai(packed), pp_ai((u16)(packed >> 16)), pp_ai(key), pp_ai(volume), pp_ai(panning), pp_ai(channel), pp_ai(set), pp_ai(offset), pp_ai(section), pp_ai(1), pp_ai(group));
                case 16384:
                    keymap = pp_call_i(0x80016EE0u, "i", "dataGetKeymap", 1, pp_ai(id));
                if (keymap != 0)
                    {
                        index = (u8)(key & 127);
                        if (pp_ld_u16(keymap + index * 8u + 0 /*Keymap.id*/) != 65535)
                            {
                                if ((pp_ld_u8(keymap + index * 8u + 3 /*Keymap.panning*/) & 128) == 0)
                                    {
                                        pan = pp_ld_u8(keymap + key * 8u + 3 /*Keymap.panning*/) - 64;
                                        pan = pan + panning;
                                        if (pan < 0)
                                            panning = 0;
                                        else
                                            if (pan > 127)
                                                panning = 127;
                                            else
                                                panning = (u8)pan;
                                    }
                                else
                                    panning = 128;
                                note = (key & 127) + pp_ld_s8(keymap + index * 8u + 2 /*Keymap.transpose*/);
                                note = note > 127 ? 127 : (note < 0 ? 0 : note);
                                priority = priority + pp_ld_s16(keymap + index * 8u + 4 /*Keymap.priority*/);
                                priority = priority > 255 ? 255 : (priority < 0 ? 0 : priority);
                                packed = (packed & 255) | ((u32)priority << 8) | ((u32)pp_ld_u16(keymap + index * 8u + 0 /*Keymap.id*/) << 16);
                                if ((pp_ld_u16(keymap + index * 8u + 0 /*Keymap.id*/) & 49152) == 0)
                                    {
                                        result = pp_call_i(0x80019ED0u, "iii", "synth_legato_try", 3, pp_ai((u8)note), pp_ai(channel), pp_ai(set));
                                        if (result != 4294967295u)
                                            return result;
                                        return pp_call_i(0x80024988u, "iiiiiiiiiii", "macStart", 11, pp_ai(packed), pp_ai(id), pp_ai((u8)(note | (key & 128))), pp_ai(volume), pp_ai(panning), pp_ai(channel), pp_ai(set), pp_ai(offset), pp_ai(section), pp_ai(1), pp_ai(group));
                                    }
                                return pp_call_i(0x80019F48u, "iiiiiiiiii", "synth_layer_start", 10, pp_ai(packed), pp_ai(id), pp_ai((u8)(note | (key & 128))), pp_ai(volume), pp_ai(panning), pp_ai(channel), pp_ai(set), pp_ai(offset), pp_ai(section), pp_ai(group));
                            }
                    }
                break;
                case 32768:
                    return pp_call_i(0x80019F48u, "iiiiiiiiii", "synth_layer_start", 10, pp_ai(packed), pp_ai((u16)(packed >> 16)), pp_ai(key), pp_ai(volume), pp_ai(panning), pp_ai(channel), pp_ai(set), pp_ai(offset), pp_ai(section), pp_ai(group));
            }
        return 4294967295u;
    }
}

PPRet pp_thunk_synthStartSound(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synthStartSound(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (u16)a[6].v.i, (u16)a[7].v.i, (u8)a[8].v.i, (s16)a[9].v.i);
    return r;
}
const PPPortInfo pp_info_synthStartSound = { "synthStartSound", 0x8001A270u, "iiiiiiiiii", 'i', 32, pp_thunk_synthStartSound, 'g' };
