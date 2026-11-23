/*
 * synthFXStart — MusyX: starts a sound effect by id.
 *
 * Looks the effect up with pp_dataGetFX(); a volume or pan of 255 is replaced
 * by the effect's own default. Starts it with synthStartSound() as an
 * external voice (key flag bit 7 set) using the effect's macro id and group.
 * Returns the voice id, or 0xFFFFFFFF if the effect is not registered.
 *
 * ROM: 0x8001B1D0 (204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
FxDescriptor *pp_dataGetFX(u16 key);
u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset);

u32 pp_synthFXStart(u16 identifier, u8 first, u8 second);

/* synthFXStart @ 0x8001B1D0. The effect is a FxDescriptor of the sound data (macro id high half in unk_2, the low and middle bytes in the top
 * two bytes of unk_4, default volume and pan in its low two bytes, flags and group after it), the one dataGetFX returns. */
u32 pp_synthFXStart(u16 identifier, u8 first, u8 second)
{
    u32 result = 4294967295u;
    const FxDescriptor *preset = pp_dataGetFX(identifier);
    if (preset != NULL) {
        if (first == 255)
            first = (u8)(preset->macro_id_low_defaults >> 8);
        if (second == 255)
            second = (u8)preset->macro_id_low_defaults;
        result = pp_synthStartSound(((u32)preset->macro_id_high << 16) | (((preset->macro_id_low_defaults >> 16) & 255u) << 8) | (preset->macro_id_low_defaults >> 24), (u8)(preset->flags | 128), first, second, 255, 255, 0, 255, preset->parameter, 0);
    }
    return result;
}

PPRet pp_thunk_synthFXStart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synthFXStart((u16)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synthFXStart = { "synthFXStart", 0x8001B1D0u, "iii", 'i', 32, pp_thunk_synthFXStart, 'g' };
