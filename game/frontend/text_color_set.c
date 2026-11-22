/*
 * text_color_set — selects the text colour by index.
 *
 * Mode 22 is the pulsing colour: the first time it starts the frame callback text_pulse_update (flag 0x80118E1C) and sets the colour to a blend of
 * the two colours at 0x80118E28 and 0x80118E2C by the pulse amount 0x8017A630. Any other mode looks up the colour in the table at 0x80118E34 (8 bytes per entry)
 * and sets it with set_text_rgba.
 *
 * ROM: 0x800B74A0 (1028 bytes)
 * Native: the pulsing flag, the amount, the two shadow words and the colour table are the globals unk_80118E1C, unk_8017A630, text_80118E28 and arr_80118E34[22] of
 * native/types.h. A colour word is big-endian: red is the top byte. The callback address passed to frame_callback_add stays a ROM address until that function takes a function pointer.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_text_color_set(s32 mode);

#include <assert.h>
void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);
void pp_frame_callback_add(s32 arg0);   /* boot/frame_callback_add.c */

/* byte `i` (0 = red) of a big-endian colour word */
static u8 color_byte(u32 word, int i)
{
    return (u8)(word >> (24 - 8 * i));
}

void pp_text_color_set(s32 mode)
{
    if (mode == 22) {
        f32 amount;
        u32 from, to;
        if (!unk_80118E1C) {
            unk_80118E1C = 1;
            pp_text_pulse_update();
            pp_frame_callback_add(0x800947F0);      /* the per-frame callback text_pulse_update (its entry address) */
        }
        from = text_80118E28.shadow_color_b;
        to = text_80118E28.shadow_color_a;
        amount = unk_8017A630;
        pp_set_text_rgba(pp_f2i_u8((f32)(s32)color_byte(from, 0) * (1.0f - amount) + (f32)(s32)color_byte(to, 0) * amount), pp_f2i_u8((f32)(s32)color_byte(from, 1) * (1.0f - amount) + (f32)(s32)color_byte(to, 1) * amount), pp_f2i_u8((f32)(s32)color_byte(from, 2) * (1.0f - amount) + (f32)(s32)color_byte(to, 2) * amount), pp_f2i_u8((f32)(s32)color_byte(from, 3) * (1.0f - amount) + (f32)(s32)color_byte(to, 3) * amount));
    } else {
        assert(mode >= 0 && mode < 22);
        pp_set_text_rgba(arr_80118E34[mode].color_0[0], arr_80118E34[mode].color_0[1], arr_80118E34[mode].color_0[2], arr_80118E34[mode].color_0[3]);
    }
}

PPRet pp_thunk_text_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_color_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_color_set = { "text_color_set", 0x800B74A0u, "i", 'v', 32, pp_thunk_text_color_set, 'g' };
