/*
 * synthStartSound — MusyX: starts a sound by id.
 *
 * The top two bits of the id in `packed` choose the kind: a SoundMacro (0),
 * a keymap (0x4000) or a layer (0x8000). The priority byte in `packed` is
 * shifted by `priorityOffset` and clamped. A macro first tries to reuse a
 * voice with synth_legato_try and otherwise starts with macStart. A
 * keymap looks up the entry for the key, transposes the note, adjusts pan
 * (an entry with bit 7 set in its pan byte forces 128) and priority, and
 * starts what it names, a macro or a layer. A layer starts with
 * synth_layer_start. Returns the voice id, or 0xFFFFFFFF.
 *
 * ROM: 0x8001A270 (872 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


/* synthStartSound. The keymap is resource data (big-endian entries: id, transpose, pan, priority), read through the
 * pointer dataGetKeymap returned. The pan of the entry is taken at `key`, not at `index`, as in the original (they differ
 * when bit 7 of the key is set). */
u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset)
{
    u16 id;
    const u8 *keymap;
    u32 result;
    s32 priority;
    s32 pan;
    s32 note;
    u8 index;
    id = (u16)(packed >> 16);
    priority = (s32)((packed >> 8) & 0xFF) + priorityOffset;
    priority = priority < 0 ? 0 : (priority > 255 ? 255 : priority);
    packed = (packed & 4294902015u) | ((u32)priority << 8);
    switch (id & 0xC000) {
    case 0:
        result = pp_synth_legato_try(key, channel, set);
        if (result != 0xFFFFFFFFu)
            return result;
        return pp_macStart(packed, (u16)(packed >> 16), key, volume, panning, channel, set, offset, section, 1, group);
    case 16384:
        keymap = pp_dataGetKeymap(id);
        if (keymap != NULL) {
            index = (u8)(key & 0x7F);
            if (mxr_be16(keymap + index * 8u + 0) != 0xFFFF) {
                if ((keymap[index * 8u + 3] & 0x80) == 0) {
                    pan = keymap[key * 8u + 3] - 64;
                    pan = pan + panning;
                    if (pan < 0)
                        panning = 0;
                    else if (pan > 127)
                        panning = 127;
                    else
                        panning = (u8)pan;
                } else {
                    panning = 128;
                }
                note = (key & 0x7F) + (s8)keymap[index * 8u + 2];
                note = note > 127 ? 127 : (note < 0 ? 0 : note);
                priority = priority + (s16)mxr_be16(keymap + index * 8u + 4);
                priority = priority > 255 ? 255 : (priority < 0 ? 0 : priority);
                packed = (packed & 0xFF) | ((u32)priority << 8) | ((u32)mxr_be16(keymap + index * 8u + 0) << 16);
                if ((mxr_be16(keymap + index * 8u + 0) & 0xC000) == 0) {
                    result = pp_synth_legato_try((u8)note, channel, set);
                    if (result != 0xFFFFFFFFu)
                        return result;
                    return pp_macStart(packed, id, (u8)(note | (key & 0x80)), volume, panning, channel, set, offset, section, 1, group);
                }
                return pp_synth_layer_start(packed, id, (u8)(note | (key & 0x80)), volume, panning, channel, set, offset, section, group);
            }
        }
        break;
    case 32768:
        return pp_synth_layer_start(packed, (u16)(packed >> 16), key, volume, panning, channel, set, offset, section, group);
    }
    return 0xFFFFFFFFu;
}
