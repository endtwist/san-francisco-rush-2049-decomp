/*
 * hud_speed_bg_anim — visibility and layout of the speed background blit.
 *
 * obj+0x2C holds the player slot in its low nibble and a mode in its high nibble: mode 1 shows the blit only with two or more players, mode 2
 * only with fewer than two. Sets its hide byte and position accordingly, calling UpdateBlit on a change, and returns 1.
 *
 * ROM: 0x800EFEA8 (600 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

#define APPLY(o) UpdateBlit(nat_map_n64(o))

s32 pp_hud_speed_bg_anim(Blit *obj);

s32 pp_hud_speed_bg_anim(Blit *obj)
{
    u32 w = obj->anim_id;                      /* +0x2C: the player slot in the low nibble, the mode in the high nibble */
    u32 kind = (w & 0xF0) >> 4;
    s32 idx = (s32)(w & 0xF);
    s32 n = nplayers;
    s32 hide;
    s32 cur;
    s32 sh;

    if (kind == 1 && n >= 2) hide = 1;
    else if (kind == 2 && n < 2) hide = 1;
    else hide = !(idx < n);
    cur = obj->hide;
    if (hide != cur) { obj->hide = (s8)hide; APPLY(obj); cur = obj->hide; }
    if (cur != 0) { obj->anim_func = 0; return 1; }
    if (speedo_on == 0) hide = 1;
    else {
        s32 pl = NAT_AT(cars, idx).slot_7C6;
        hide = NAT_AT(game_car, pl).place_locked_EF == 1;
    }
    if (hide != cur) { obj->hide = (s8)hide; APPLY(obj); cur = obj->hide; }
    if (cur != 0) return 1;
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B4200u, "i", "text_font_set", 1, pp_ai(nplayers == 1 ? 4 : 1));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    sh = font_char_width(0x38);
    n = nplayers;
    /* the entry of player idx among n players: 4 entries per player count (flat index n * 4 + idx) */
    obj->x = (s16)(u16)((u32)NAT_AT(speedo_pos, n * 4 + idx).x - (u32)sh * 2u - 2u);
    n = nplayers;
    obj->y = (s16)(u16)((u32)(n == 1) + (u32)NAT_AT(speedo_pos, n * 4 + idx).y);
    obj->state = 100;
    obj->alpha = unk_80116187;
    APPLY(obj);
    return 1;
}

PPRet pp_thunk_hud_speed_bg_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_speed_bg_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_speed_bg_anim = { "hud_speed_bg_anim", 0x800EFEA8u, "i", 'i', 32, pp_thunk_hud_speed_bg_anim, 'o' };
