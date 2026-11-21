/*
 * battle_round_text_draw — battle-mode HUD task that draws the round or score line.
 *
 * The HUD task handler (descriptor at 0x801172C4; the argument is the task record). A
 * pending pad-config flag (+0x1A) is consumed first with Input_ApplyPadConfig and, if it
 * is still set, the frame is skipped. Otherwise, holding the 0x801461D0 queue lock with
 * slot 13, it formats the line into a stack buffer (fcvt_wrapper with format 0x801210CC or
 * 0x801210E0, a fixed string-table entry for states 7 and 8, empty for state 6), picks its
 * colour with dispatch_handler and draws it centred on the anchor at 0x80117280
 * (object_manager_update is the text width). Returns 1.
 *
 * ROM: 0x8010B5D0 (556 bytes)
 * Native: the task record is a Blit; the 56-byte frame buffer is a local array (nat_frame_local; it starts from the bytes the original's frame held and is staged
 * for the text sprintf callee that fills it); the player's name is the string inside the note object the player handle names (nat_peek_u32 of the handle's first word, as
 * results_standings_text); the strings are the language tables (nat_str_entry); the formats 0x801210CC and 0x801210E0 are ROM
 * strings handed to the text sprintf callee as their addresses. The text, font, colour and blit callees are called directly (under the harness NAT_CALL replays the
 * recorded registry call); text_sprintf has no native function (a ROM-only variadic) and stays a registry call.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

extern void pp_UpdateBlit(Blit *spr);                      /* hud/UpdateBlit.c */
extern void pp_text_depth_set(f32 value);                  /* frontend/text_depth_set.c */
extern s32 pp_text_font_set(s32 selection);                /* frontend/text_font_set.c */
extern void pp_text_color_set(s32 mode);                   /* frontend/text_color_set.c */
extern s32 pp_text_width(const u8 *str, s16 maxlen);       /* frontend/text_width.c */
extern void pp_text_draw(s16 x, s16 y, const u8 *object);  /* frontend/text_draw.c */

s32 pp_battle_round_text_draw(Blit *rec);

s32 pp_battle_round_text_draw(Blit *rec)
{
    u8 buf[0x38];
    u32 buf_addr;
    s32 x, y;
    const u8 *str;
    u32 w;

    if (rec->hide != 0) {
        rec->hide = 0;
        NAT_CALL(UpdateBlit(nat_map_n64(rec)), pp_UpdateBlit(rec));
        if (rec->hide != 0)
            return 1;
    }
    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 0x98, 0x60);
    NAT_LOAD_BYTES(buf_addr, buf, sizeof buf);
    NAT_CALL(text_depth_set(0.0f), pp_text_depth_set(0.0f));
    rom_osRecvMesg(nat_map_n64(&arr_801461C0[4]), 0, 1);
    NAT_CALL((void)text_font_set(13), (void)pp_text_font_set(13));
    rom_osSendMesg(nat_map_n64(&arr_801461C0[4]), 0, 0);
    x = pause_panel.anchor_x;
    y = pause_panel.anchor_y;
    str = buf;
    if (unk_80117284.unk_CC != 0) {
        pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf_addr), pp_ai(0x801210CCu),
                  pp_ai((u32)unk_8015698C + 1u), pp_ai(nat_be32(lang_text.strs, 0x3A4)));
        NAT_CALL(text_color_set(1), pp_text_color_set(1));
    } else {
        s32 st = walk_disable;

        if (st == 7 || st == 8) {
            u32 idx = nat_be16(lang_text.header, 0x70);

            str = nat_str_entry(lang_text.strings, idx * 4u + (u32)st * 4u);
            NAT_CALL(text_color_set(1), pp_text_color_set(1));
        } else if (st == 6) {
            buf[0] = 0;
        } else {
            u32 t = (u32)unk_8015698C;
            const default_car_t *handle = NAT_AT(players, t).handle_48;
            u32 rp = handle ? nat_map_n64(handle) : 0;
            u32 idx = nat_be16(lang_text.header, 0x70);

            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf_addr), pp_ai(0x801210E0u),
                      pp_ai(nat_peek_u32(rp) + 0x14u), pp_ai(nat_be32(lang_text.strings, idx * 4u)));
            NAT_CALL(text_color_set(NAT_AT(arr_801146AC, t)), pp_text_color_set(NAT_AT(arr_801146AC, t)));
        }
    }
    if (str == buf)
        NAT_STAGE_BYTES(buf_addr, buf, sizeof buf);
    NAT_CALL(w = (u32)text_width(nat_map_n64(str), -1), w = (u32)pp_text_width(str, -1));
    NAT_CALL(text_draw((s32)(s16)((u32)x - (w >> 1)), y, nat_map_n64(str)), pp_text_draw((s16)((u32)x - (w >> 1)), (s16)y, str));
    NAT_CALL(text_depth_set(-1.0f), pp_text_depth_set(-1.0f));
    nat_local_release(buf);
    return 1;
}

PPRet pp_thunk_battle_round_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_battle_round_text_draw((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_battle_round_text_draw = { "battle_round_text_draw", 0x8010B5D0u, "i", 'i', 32, pp_thunk_battle_round_text_draw, 'o' };
