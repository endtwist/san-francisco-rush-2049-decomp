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
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"

/* synthFXStart. The effect is a descriptor of the sound data (musyx_native.h: fx_desc_*), the one dataGetFX returns. */
u32 pp_synthFXStart(u16 identifier, u8 first, u8 second)
{
    u32 result = 0xFFFFFFFFu;
    u8 *preset = pp_dataGetFX(identifier);
    if (preset != NULL) {
        if (first == 255)
            first = fx_desc_default_volume(preset);
        if (second == 255)
            second = fx_desc_default_pan(preset);
        result = pp_synthStartSound(fx_desc_macro_id(preset), (u8)(fx_desc_flags(preset) | 0x80), first, second, 255, 255, 0, 255, *fx_desc_parameter(preset), 0);
    }
    return result;
}
