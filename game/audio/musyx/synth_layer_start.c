/*
 * synth_layer_start — MusyX synth: starts a layer, one voice for each of its
 * entries.
 *
 * Looks up the layer table (dataGetLayer()) and, for each 12-byte entry
 * whose key range covers the key, works out the transposed note, pan (unless
 * its pan byte has bit 7 set, which forces 128), volume and priority from
 * the entry. Legato is tried first (synth_legato_try()). Entries that name a
 * SoundMacro are started with macStart(); the voices are chained as parent
 * and child and the first one's public id is returned (0xFFFFFFFF if nothing
 * started).
 *
 * ROM: 0x80019F48 (808 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_dataGetLayer(u16 key, u16 *auxiliary);
u32 pp_synth_legato_try(u8 key, u8 channel, u8 set);
u32 pp_vidMakeNew(VoiceState *state);
u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group);

u32 pp_synth_layer_start(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group);

/* synth_layer_start @ 0x80019F48. The layer table is resource data (12-byte big-endian entries: id, low key, high key, transpose, volume,
 * priority, pan), read through the window of the address dataGetLayer returned; the entry count comes back in a word of the
 * frame the original passed (mxl_slot). */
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
    result = 4294967295u;
    layer = mxr_from(pp_dataGetLayer((u16)(packed >> 16), &layer_count));
    if (layer != NULL) {
        count = (s32)layer_count;
        for (i = 0; i < count; i++, layer += 12) {
            u32 id = mxr_be16(layer + 0);
            if (id == 65535 || layer[2] > (key & 127) || layer[3] < (key & 127))
                continue;
            note = (key & 127) + (s8)layer[4];
            note = note > 127 ? 127 : (note < 0 ? 0 : note);
            current = pp_synth_legato_try((u8)note, channel, set);
            if (current != 4294967295u)
                return current;
            priority = (s32)((packed >> 8) & 255);
            if ((layer[8] & 128) == 0) {
                pan = layer[8] - 64;
                pan = pan + panning;
                pan = pan < 0 ? 0 : (pan > 127 ? 127 : pan);
            } else {
                pan = 128;
            }
            scaled = (u8)(volume * layer[5] / 127);
            priority = priority + (s16)mxr_be16(layer + 6);
            priority = priority > 255 ? 255 : (priority < 0 ? 0 : priority);
            nextPacked = (packed & 255) | ((u32)priority << 8) | (id << 16);
            if ((id & 49152) == 0) {
                if (result == 4294967295u) {
                    previous = pp_macStart(nextPacked, allocation, (u8)(note | (key & 128)), scaled, (u8)pan, channel, set, offset, section, 0, group);
                    if (previous != 4294967295u)
                        result = pp_vidMakeNew(&NAT_AT(synth_voice_table, previous & 255));
                } else {
                    current = pp_macStart(nextPacked, allocation, (u8)(note | (key & 128)), scaled, (u8)pan, channel, set, offset, section, 0, group);
                    if (current != 4294967295u) {
                        NAT_AT(synth_voice_table, previous & 255).next_identifier = current;
                        NAT_AT(synth_voice_table, current & 255).parent_identifier = previous;
                        previous = current;
                    }
                }
            }
        }
    }
    return result;
}

PPRet pp_thunk_synth_layer_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_layer_start(a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (u8)a[6].v.i, (u16)a[7].v.i, (u16)a[8].v.i, (u8)a[9].v.i);
    return r;
}
const PPPortInfo pp_info_synth_layer_start = { "synth_layer_start", 0x80019F48u, "iiiiiiiiii", 'i', 32, pp_thunk_synth_layer_start, 'g' };
