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
#include "rom_calls.h"

u32 pp_synth_layer_start(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group);

u32 pp_synth_layer_start(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group)
{
    PP_FRAME(_fp, 8);
    {
        u32 layer;
        u32 result;
        u32 previous;
        u32 current;
        u32 nextPacked;
        s32 i;
        s32 note;
        s32 pan;
        s32 priority;
        u8 scaled;
        result = 4294967295u;
        layer = dataGetLayer((u16)(packed >> 16), _fp + 0);
        if (layer != 0)
            {
                for (i = 0; i < pp_ld_u16(_fp + 0); i++, ({ u32 _o = layer; layer += 12u; _o; }))
                    {
                        if (pp_ld_u16(layer + 0 /*Layer.id*/) == 65535 || pp_ld_u8(layer + 2 /*Layer.low*/) > (key & 127) || pp_ld_u8(layer + 3 /*Layer.high*/) < (key & 127))
                            continue;
                        note = (key & 127) + pp_ld_s8(layer + 4 /*Layer.transpose*/);
                        note = note > 127 ? 127 : (note < 0 ? 0 : note);
                        current = synth_legato_try((u8)note, channel, set);
                        if (current != 4294967295u)
                            return current;
                        priority = (s32)((packed >> 8) & 255);
                        if ((pp_ld_u8(layer + 8 /*Layer.panning*/) & 128) == 0)
                            {
                                pan = pp_ld_u8(layer + 8 /*Layer.panning*/) - 64;
                                pan = pan + panning;
                                pan = pan < 0 ? 0 : (pan > 127 ? 127 : pan);
                            }
                        else
                            pan = 128;
                        scaled = (u8)pp_div_s32(volume * pp_ld_u8(layer + 5 /*Layer.volume*/), 127);
                        priority = priority + pp_ld_s16(layer + 6 /*Layer.priority*/);
                        priority = priority > 255 ? 255 : (priority < 0 ? 0 : priority);
                        nextPacked = (packed & 255) | ((u32)priority << 8) | ((u32)pp_ld_u16(layer + 0 /*Layer.id*/) << 16);
                        if ((pp_ld_u16(layer + 0 /*Layer.id*/) & 49152) == 0)
                            {
                                if (result == 4294967295u)
                                    {
                                        previous = macStart(nextPacked, allocation, (u8)(note | (key & 128)), scaled, (u8)pan, channel, set, offset, section, 0, group);
                                        if (previous != 4294967295u)
                                            result = vidMakeNew(0x8004BEB8u + (previous & 255) * 416u);
                                    }
                                else
                                    {
                                        current = macStart(nextPacked, allocation, (u8)(note | (key & 128)), scaled, (u8)pan, channel, set, offset, section, 0, group);
                                        if (current != 4294967295u)
                                            {
                                                pp_st_u32(0x8004BEB8u + (previous & 255) * 416u + 16 /*Voice.child*/, current);
                                                pp_st_u32(0x8004BEB8u + (current & 255) * 416u + 20 /*Voice.parent*/, previous);
                                                previous = current;
                                            }
                                    }
                            }
                    }
            }
        return result;
    }
}

PPRet pp_thunk_synth_layer_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_layer_start(a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (u8)a[6].v.i, (u16)a[7].v.i, (u16)a[8].v.i, (u8)a[9].v.i);
    return r;
}
const PPPortInfo pp_info_synth_layer_start = { "synth_layer_start", 0x80019F48u, "iiiiiiiiii", 'i', 32, pp_thunk_synth_layer_start, 'g' };
