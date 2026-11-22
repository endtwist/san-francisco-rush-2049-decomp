/*
 * text_depth_set — sets the depth used for text.
 *
 * Stores the value in 0x80114744. A positive value sets bit 0x10 of 0x80149B88 and passes the value to ui_prim_depth_set; otherwise the bit is cleared.
 *
 * ROM: 0x800B65B4 (232 bytes)
 * Native: the depth is unk_80114744.unk_0, bit 0x10 of the text flag word is text.flags (native/types.h). The call to ui_prim_depth_set stays a registry call.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_ui_prim_depth_set(u16 depth);

void pp_text_depth_set(f32 value);

void pp_text_depth_set(f32 value)
{
    unk_80114744.unk_0 = value;
    if (value > 0.0f) {
        text.flags |= 16;
        pp_ui_prim_depth_set((u16)pp_f2i_u32(value));
    } else {
        text.flags &= ~16u;
    }
}

PPRet pp_thunk_text_depth_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_depth_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_text_depth_set = { "text_depth_set", 0x800B65B4u, "f", 'v', 32, pp_thunk_text_depth_set, 'g' };
