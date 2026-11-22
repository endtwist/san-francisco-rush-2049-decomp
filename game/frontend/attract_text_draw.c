/*
 * attract_text_draw — blit callback of the attract-mode text pages.
 *
 * Hides the blit (UpdateBlit) unless game state bit 8 is set and the flag word at 0x80138660 is not 0. Otherwise it draws the page title (the string table entry the
 * page index at 0x80154394 selects) and under it the page's lines (up to the line count at 0x801543B0, from the page table at 0x80114A0C), at the corner the
 * mode word 0x801543A0 names.
 *
 * ROM: 0x8010A53C (616 bytes)
 * Native: the blit is a `Blit *` (hide at +0x1A); the game state is gstate, the flag word unk_80138660, the page index unk_80154394, the corner mode unk_801543A0, the corner
 * insets unk_801543A8 and the line count unk_801543B0; the title is the entry that the header halfword 0 indexes in lang_text.strings (native/nat_str.h); the page lines are the
 * strs of arr_80114A0C (pointers to static strings, handed on to text_draw as their addresses).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_UpdateBlit(Blit *spr);
s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);

s32 pp_attract_text_draw(Blit *blt);

static void text_at(s32 x, s32 y, u32 s)
{
    text_draw((s32)(s16)x, (s32)(s16)y, s);
}

s32 pp_attract_text_draw(Blit *blt)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s32 hv = (gstate & 8) == 0;
    s32 hide;
    s32 x, y, i;

    if (!hv) hv = unk_80138660 == 0;
    hide = blt->hide;
    if (hv != hide) {
        blt->hide = (s8)(u8)hv;
        pp_UpdateBlit(blt);
        hide = blt->hide;
    }
    if (hide != 0) return 1;
    switch ((u32)unk_801543A0) {
    case 0: x = 30; y = 30; break;
    case 1: x = 0x122 - (s32)unk_801543A8; y = 30; break;
    case 2: x = 30; y = 0x9B - (s32)unk_801543B0 * 10; break;
    default: x = 0x122 - (s32)unk_801543A8; y = 0x9B - (s32)unk_801543B0 * 10; break;
    }
    rom_osRecvMesg(lock, 0, 1);
    pp_text_font_set(0xB);
    rom_osSendMesg(lock, 0, 0);
    pp_text_color_set(0xE);
    x = (s16)x;
    text_at(x, y, nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0) * 4u + (u32)(unk_80154394 * 4))));
    pp_text_color_set(1);
    y += 15;
    for (i = 0; i < (s32)unk_801543B0; i++, y += 10)
        text_at(x, y, nat_map_n64(NAT_AT(arr_80114A0C, unk_80154394).strs[nat_index(i, 11, __LINE__)]));
    return 1;
}

PPRet pp_thunk_attract_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_attract_text_draw((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_attract_text_draw = { "attract_text_draw", 0x8010A53Cu, "i", 'i', 32, pp_thunk_attract_text_draw, 'o' };
