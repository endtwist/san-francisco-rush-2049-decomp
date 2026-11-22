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
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_dataGetFX(u16 key);
u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset);

u32 pp_synthFXStart(u16 identifier, u8 first, u8 second);

/* synthFXStart @ 0x8001B1D0. The effect descriptor is a 12-byte entry of the loaded sound data (macro id high half at +2, low and middle
 * bytes at +4 / +5, default volume and pan at +6 / +7, flags at +8, group at +9), read through the window of the address dataGetFX
 * returned. */
u32 pp_synthFXStart(u16 identifier, u8 first, u8 second)
{
    u32 result = 4294967295u;
    const u8 *preset = mxr_from(pp_dataGetFX(identifier));
    if (preset != NULL) {
        if (first == 255)
            first = preset[6];
        if (second == 255)
            second = preset[7];
        result = pp_synthStartSound(((u32)mxr_be16(preset + 2) << 16) | ((u32)preset[5] << 8) | preset[4], (u8)(preset[8] | 128), first, second, 255, 255, 0, 255, preset[9], 0);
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
