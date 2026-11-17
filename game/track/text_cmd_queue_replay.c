/*
 * text_cmd_queue_replay — applies the saved text style for the current menu mode.
 *
 * Does nothing while the byte at 0x8011474C is 0. Otherwise, under the display
 * lock (0x801461D0), it stores arg in 0x8011473C, loads the default style
 * (text_style_defaults), selects fonts (text_font_set) and passes the style
 * state at 0x80149D92 to 0x80149DD8 through text_char_spacing_set and text_line_spacing_set.
 *
 * ROM: 0x800ED804 (712 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_text_cmd_queue_replay(s32 arg);

/* text_cmd_queue_replay @ 0x800ED804 */
void pp_text_cmd_queue_replay(s32 arg)
{
    PP_FRAME(_fp, 8);
    {
        s32 i;
        s32 n;
        u32 p;
        if (pp_ld_s8(0x8011474Cu) == 0)
            return;
        rom_osRecvMesg(0x801461D0u, 0, 1);
        pp_st_s8(0x8011473Cu, (s8)arg);
        text_style_defaults(0x80149B48u, 0x80114748u, 0x80149D92u, 0x80149D9Eu, 0x80149DA0u, 0x80149B60u, 0x80149B70u);
        text_font_set((s32)pp_ld_s8(0x80149DA0u));
        pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) & 32768);
        n = pp_ld_s32(0x80149DD0u);
        for (i = 0; i < n; )
            {
                u32 op = pp_ld_u8(0x80149DD8u + (u32)i * 1u);
                p = 0x80149DD8u + (u32)(i + 1) * 1u;
                i++;
                if (op >= 7)
                    continue;
                switch (op)
                    {
                        case ((u32)0):
                            i++;
                        text_font_set((s32)pp_ld_u8(p + 0 * 1u));
                        n = pp_ld_s32(0x80149DD0u);
                        break;
                        case ((u32)1):
                            i++;
                        text_line_spacing_set((s32)pp_ld_u8(p + 0 * 1u));
                        n = pp_ld_s32(0x80149DD0u);
                        break;
                        case ((u32)2):
                            i++;
                        text_char_spacing_set((s32)pp_ld_u8(p + 0 * 1u));
                        n = pp_ld_s32(0x80149DD0u);
                        break;
                        case ((u32)3):
                            {
                                s16 x = (s16)((pp_ld_u8(p + 0 * 1u) << 8) | pp_ld_u8(p + 1 * 1u));
                                s16 y = (s16)((pp_ld_u8(p + 2 * 1u) << 8) | pp_ld_u8(p + 3 * 1u));
                                if (x != -32768)
                                    pp_st_s16(0x80149D92u, x);
                                if (y != -32768)
                                    pp_st_s16(0x80149D9Eu, y);
                                i = i + 4;
                                break;
                            }
                        case ((u32)4):
                            {
                                i = i + 4;
                                pp_st_u32(_fp + 0, ((u32)pp_ld_u8(p + 0 * 1u) << 24) | ((u32)pp_ld_u8(p + 1 * 1u) << 16) | ((u32)pp_ld_u8(p + 2 * 1u) << 8) | pp_ld_u8(p + 3 * 1u));
                                screen_fade_set(pp_ld_f32(_fp + 0));
                                n = pp_ld_s32(0x80149DD0u);
                                break;
                            }
                        case ((u32)5):
                            set_text_rgba(pp_ld_u8(p + 0 * 1u), pp_ld_u8(p + 1 * 1u), pp_ld_u8(p + 2 * 1u), pp_ld_u8(p + 3 * 1u));
                        i = i + 4;
                        n = pp_ld_s32(0x80149DD0u);
                        break;
                        case ((u32)6):
                            {
                                s32 len = pp_ld_u8(p + 0 * 1u);
                                i++;
                                text_glyphs_emit(0x80149DD8u + (u32)i * 1u, len);
                                n = pp_ld_s32(0x80149DD0u);
                                i = i + len;
                                break;
                            }
                    }
            }
        rom_osSendMesg(0x801461D0u, 0, 0);
    }
}

PPRet pp_thunk_text_cmd_queue_replay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_cmd_queue_replay((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_cmd_queue_replay = { "text_cmd_queue_replay", 0x800ED804u, "i", 'v', 32, pp_thunk_text_cmd_queue_replay, 'g' };
