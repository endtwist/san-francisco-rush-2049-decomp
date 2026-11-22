/*
 * title_text_draw — draws a centred title line.
 *
 * Sets depth 0, draws the string (text table 0x8017A4E4, centred through text_draw_wrapped) with the flag 0x801613E8 choosing the layout; the plain arm (flag not 1) also sets text colour 1.
 *
 * ROM: 0x80100B8C (408 bytes)
 * Native: the flag is unk_801613E8, the alignment words are justify / justify_v, the lock is arr_801461C0[4]; the strings are the language table entries 32 and 33
 * (native/nat_str.h) and the static title text title_text (the 12 bytes at 0x8012029C).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

#undef title_text_draw /* rom_calls.h: the registry call macro of this function */

s32 pp_title_text_draw(s32 arg0);

static void font_lock_set(u32 lock, s32 v)
{
    rom_osRecvMesg(lock, 0, 1);
    text_font_set(v);
    rom_osSendMesg(lock, 0, 0);
}

s32 pp_title_text_draw(s32 arg0)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);

    (void)arg0;
    text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    if (unk_801613E8 == 1) {
        font_lock_set(lock, 13);
        text_color_set(22);
        pp_text_draw_wrapped(160, 10, 320, 110, -1, 0, title_text);
        pp_text_draw_wrapped(160, 190, 320, 110, -1, 0, nat_str_entry(lang_text.strs, 33 * 4));
    } else {
        font_lock_set(lock, 11);
        text_color_set(22);
        pp_text_draw_wrapped(160, 185, 320, 110, -1, 0, nat_str_entry(lang_text.strs, 32 * 4));
        text_color_set(1);
    }
    justify_v = 3;
    justify = 0;
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_title_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_title_text_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_title_text_draw = { "title_text_draw", 0x80100B8Cu, "i", 'i', 32, pp_thunk_title_text_draw, 'o' };
