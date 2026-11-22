/*
 * AnimateSpeed — draws each player's three-digit speed readout.
 *
 * For each player whose car is not finished: speed = |(s16 at 0x80152818[p]+0xF8 >> 2) * K| with K = 0x801245AC (times 0x801245B0 when the
 * units flag 0x801613AA is set). It draws the hundreds, tens and units digits one by one, each over a dim '8', then the units label string
 * (string table +0x32C or +0x328) below.
 *
 * ROM: 0x800EF8F4 (1460 bytes)
 * Native: the players are cars[i] / game_car[i], the anchors speedo_pos (flat entry n * 4 + i), the units label the language string at +0x32C (km/h) or
 * +0x328 of lang_text.strs (native/nat_str.h); the two text buffers are locals that get their frame addresses for text_draw (nat_frame_local); the font
 * header bytes are the loader's NlFontMetrics (native/nat_font.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_font.h"
#include "rom_calls.h"
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_font_tables_refresh(s32 force);
s32 pp_font_char_width(u16 id);

s32 pp_AnimateSpeed(s32 arg0);

static void locked_slot(u32 lock, s32 sel)
{
    rom_osRecvMesg(lock, 0, 1);
    text_font_set(sel);
    rom_osSendMesg(lock, 0, 0);
}

s32 pp_AnimateSpeed(s32 arg0)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);      /* 0x801461D0 */
    u8 buf[4];                                     /* 2-byte string: char, NUL (frame +0x114) */
    u8 digits[4];                                  /* 3 ASCII digits (frame +0x118) */
    u32 buf_addr;
    u32 digits_addr;
    s32 step, i;

    (void)arg0;                                    /* ROM only spills it to its home slot */
    if (speedo_on == 0)
        return 1;
    memset(buf, 0, sizeof buf);
    memset(digits, 0, sizeof digits);
    buf_addr = nat_frame_local(buf, sizeof buf, 0x120, 0x114);
    digits_addr = nat_frame_local(digits, sizeof digits, 0x120, 0x118);
    (void)digits_addr;
    text_depth_set(0.0f);
    justify_v = 3;
    justify = 1;
    locked_slot(lock, nplayers == 1 ? 4 : 1);
    step = pp_font_char_width(0x38) + 1;

    for (i = 0; i < nplayers; i++) {
        s32 np = nplayers;
        f32 f0, f6;
        s32 x, y, ylab, d;
        s16 y16;
        s32 k;
        const SpeedoSlot *at;
        const u8 *lab;
        NlFontMetrics *bank;
        u8 t1;

        if (NAT_AT(game_car, NAT_AT(cars, i).slot_7C6).place_locked_EF == 1)
            continue;
        f0 = (f32)(NAT_AT(game_car, i).branch >> 2) * speed_k;
        if (metric != 0)
            f0 = f0 * speed_kph;
        if (f0 < 0.0f)
            f0 = -f0;
        f6 = f0 / 100.0f;
        at = &NAT_AT(speedo_pos, np * 4 + i);
        y = at->y;
        x = at->x - step;
        digits[0] = (u8)(pp_rem_s32(pp_f2i_s32(f6), 10) + 0x30);
        digits[1] = (u8)(pp_rem_s32(pp_f2i_s32(f0 / 10.0f), 10) + 0x30);
        digits[2] = (u8)(pp_rem_s32(pp_f2i_s32(f0), 10) + 0x30);
        locked_slot(lock, np == 1 ? 4 : 1);

        y16 = (s16)y;                              /* lh 0x10a(sp): low half of the y word */
        for (k = 0; k != 3; k++, x += step) {
            u8 c;

            buf[1] = 0;
            c = digits[k];
            if (c != 0x3A && c != 0x2E) {          /* not ':' / '.': draw the '8' ghost first */
                buf[0] = 0x38;
                text_color_set(0);
                text_draw((s32)(s16)x, (s32)y16, buf_addr);
                c = digits[k];
            }
            buf[0] = c;
            text_color_set(14);
            text_draw((s32)(s16)x, (s32)y16, buf_addr);
        }

        x = NAT_AT(speedo_pos, nplayers * 4 + i).x;
        /* inlined object_bytes_sum_global(): the font metrics after two pp_text_font_tables_refresh(0) calls */
        pp_text_font_tables_refresh(0);
        bank = nat_font_current();
        t1 = bank->hdr.b2;
        pp_text_font_tables_refresh(0);
        bank = nat_font_current();
        d = (s16)(bank->hdr.b3 + t1);
        ylab = y + d - 4;
        locked_slot(lock, 12);
        lab = nat_str_entry(lang_text.strs, metric != 0 ? 0x32C : 0x328);
        text_color_set(0);
        pp_text_draw((s32)(s16)(x + 1), (s32)(s16)(ylab + 1), lab);
        lab = nat_str_entry(lang_text.strs, metric != 0 ? 0x32C : 0x328);
        text_color_set(1);
        pp_text_draw((s32)(s16)x, (s32)(s16)ylab, lab);
    }
    justify_v = 3;
    justify = 0;
    text_depth_set(-1.0f);
    nat_local_release(buf);
    nat_local_release(digits);
    return 1;
}

PPRet pp_thunk_AnimateSpeed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_font_attach();
    r.i = (u32)pp_AnimateSpeed((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateSpeed = { "AnimateSpeed", 0x800EF8F4u, "i", 'i', 32, pp_thunk_AnimateSpeed, 'o' };
