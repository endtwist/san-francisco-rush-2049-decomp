/*
 * synth_layer_start — MusyX synth: starts a layer, one voice for each of its
 * entries.
 *
 * Looks up the layer table (dataGetLayer) and, for each entry
 * whose key range covers the key, works out the transposed note, pan (unless
 * its pan byte has bit 7 set, which forces 128), volume and priority from
 * the entry. Legato is tried first (synth_legato_try). Entries that name a
 * SoundMacro are started with macStart; the voices are chained as parent
 * and child and the first one's public id is returned (0xFFFFFFFF if nothing
 * started).
 *
 * ROM: 0x80019F48 (808 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "musyx.h"


/* synth_layer_start. The layer table is resource data (big-endian entries: id, low key, high key, transpose, volume,
 * priority, pan), read through the pointer dataGetLayer returned; the entry count comes back through layer_count. */
u32 pp_synth_layer_start(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group)
{
    u16 layer_count = 0;
    const u8 *layer;
    u32 result;
    u32 previous = 0;
    u32 current;
    u32 nextPacked;
    s32 i;
    s32 count;
    s32 note;
    s32 pan;
    s32 priority;
    u8 scaled;
    result = 0xFFFFFFFFu;
    layer = pp_dataGetLayer((u16)(packed >> 16), &layer_count);
    if (layer != NULL) {
        count = (s32)layer_count;
        for (i = 0; i < count; i++, layer += 12) {
            u32 id = mxr_be16(layer + 0);
            if (id == 0xFFFF || layer[2] > (key & 0x7F) || layer[3] < (key & 0x7F))
                continue;
            note = (key & 0x7F) + (s8)layer[4];
            note = note > 127 ? 127 : (note < 0 ? 0 : note);
            current = pp_synth_legato_try((u8)note, channel, set);
            if (current != 0xFFFFFFFFu)
                return current;
            priority = (s32)((packed >> 8) & 0xFF);
            if ((layer[8] & 0x80) == 0) {
                pan = layer[8] - 64;
                pan = pan + panning;
                pan = pan < 0 ? 0 : (pan > 127 ? 127 : pan);
            } else {
                pan = 128;
            }
            scaled = (u8)(volume * layer[5] / 127);
            priority = priority + (s16)mxr_be16(layer + 6);
            priority = priority > 255 ? 255 : (priority < 0 ? 0 : priority);
            nextPacked = (packed & 0xFF) | ((u32)priority << 8) | (id << 16);
            if ((id & 0xC000) == 0) {
                if (result == 0xFFFFFFFFu) {
                    previous = pp_macStart(nextPacked, allocation, (u8)(note | (key & 0x80)), scaled, (u8)pan, channel, set, offset, section, 0, group);
                    if (previous != 0xFFFFFFFFu)
                        result = pp_vidMakeNew(&NAT_AT(synth_voice_table, previous & 0xFF));
                } else {
                    current = pp_macStart(nextPacked, allocation, (u8)(note | (key & 0x80)), scaled, (u8)pan, channel, set, offset, section, 0, group);
                    if (current != 0xFFFFFFFFu) {
                        NAT_AT(synth_voice_table, previous & 0xFF).next_identifier = current;
                        NAT_AT(synth_voice_table, current & 0xFF).parent_identifier = previous;
                        previous = current;
                    }
                }
            }
        }
    }
    return result;
}
