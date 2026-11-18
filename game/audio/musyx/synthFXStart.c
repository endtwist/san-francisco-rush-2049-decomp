/*
 * synthFXStart — MusyX: starts a sound effect by id.
 *
 * Looks the effect up with dataGetFX(); a volume or pan of 255 is replaced
 * by the effect's own default. Starts it with synthStartSound() as an
 * external voice (key flag bit 7 set) using the effect's macro id and group.
 * Returns the voice id, or 0xFFFFFFFF if the effect is not registered.
 *
 * ROM: 0x8001B1D0 (204 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "records.h"

u32 pp_synthFXStart(u16 identifier, u8 first, u8 second);

u32 pp_synthFXStart(u16 identifier, u8 first, u8 second)
{
    {
        u32 preset;
        u32 result;
        result = 4294967295u;
        preset = dataGetFX(identifier);
        if (preset != 0)
            {
                if (first == 255)
                    first = pp_ld_u8(preset + 6 /*Preset.default_first*/);
                if (second == 255)
                    second = pp_ld_u8(preset + 7 /*Preset.default_second*/);
                result = synthStartSound(((u32)pp_ld_u16(preset + 2 /*Preset.high*/) << 16) | ((u32)pp_ld_u8(preset + 5 /*Preset.middle*/) << 8) | pp_ld_u8(preset + 4 /*Preset.low*/), (u8)(pp_ld_u8(preset + 8 /*Preset.flags*/) | 128), first, second, 255, 255, 0, 255, LDR(heap_80097798_6880, preset, parameter), 0);
            }
        return result;
    }
}

PPRet pp_thunk_synthFXStart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synthFXStart((u16)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synthFXStart = { "synthFXStart", 0x8001B1D0u, "iii", 'i', 32, pp_thunk_synthFXStart, 'g' };
