/*
 * text_style_reset — resets the text drawing style.
 *
 * Under the display lock (gfx_mq, the fifth word of ghost_port_status) it loads the default text style (text_style_defaults on the
 * colour, fade amount, x, y, font, line gap and character gap of the text record), selects the font held in text.font, sets text.flags
 * to 0 (0x8000 when the video height is at least 221) and clears the first byte of text_queue_on and the byte text_replay_mode.
 *
 * ROM: 0x800EDCE8 (216 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "native/nat_lock_ids.h"


void text_style_reset(void);
void pp_text_style_defaults(u32 *rgba, f32 *amount, s16 *x, s16 *y, s8 *bank, s8 *mode, s8 *variant);
s32 pp_text_font_set(s32 selection);

/* the first byte of text_queue_on (the big-endian top byte of the word): the only access to the float is this byte write */
static void byte0_clear(f32 *w)
{
    u32 bits;

    memcpy(&bits, w, sizeof bits);
    bits &= 0x00FFFFFFu;
    memcpy(w, &bits, sizeof bits);
}

void text_style_reset(void)
{

    nat_lock_take(NAT_LOCK_FONT);
    pp_text_style_defaults(&text.color, &text_defaults.fade_amount, &text.x, &text.y, &text.font, &text.line_gap, (s8 *)&text.char_gap);
    pp_text_font_set((s32)text.font);
    text.flags = video.height >= 221 ? 0x8000u : 0u;
    byte0_clear(&text_queue_on[0]);
    text_replay_mode = 0;
    nat_lock_give(NAT_LOCK_FONT);
}

PPRet pp_thunk_text_style_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    text_style_reset();
    return r;
}
const PPPortInfo pp_info_text_style_reset = { "text_style_reset", 0x800EDCE8u, "", 'v', 32, pp_thunk_text_style_reset, 'g' };
