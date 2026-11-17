/*
 * audio_options_layout_measure — measures the audio options screen and
 * stores its box layout.
 *
 * Under the graphics lock (0x801461D0) it selects font 10 and measures the
 * four option rows: the widest label (w0) from the label string table at
 * 0x8017A4F0, and the widest value text (w1) per row: rows 0-1 the fixed
 * strings at 0x8011F6E8/0x8011F6EC, row 2 fourteen
 * upper-cased strings (the 12 names at 0x80110030 plus two looked up
 * elsewhere), row 3 two strings from the same table. Results go to
 * 0x80110650: [1] width = w0 + w1 + 10, [2] height = line height * rows,
 * [0] x = 160 - width / 2, [3] value column x = x + w0 + 5.
 *
 * ROM: 0x800D6E7C (852 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_audio_options_layout_measure(void);


void pp_audio_options_layout_measure(void)
{
    PP_FRAME(_fp, 48);
    {
        u32 w0;
        u32 w1;
        u32 v;
        s32 row;
        s32 off;
        s32 count;
        s32 i;
        u32 p;
        u8 c;
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(10);
        rom_osSendMesg(0x801461D0u, 0, 0);
        w0 = 0;
        count = 0;
        w1 = 0;
        row = 0;
        off = 0;
        do
            {
                v = text_width(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 78 * 1u) * 4) * 1u + (u32)off * 1u), -1);
                if (w0 < v)
                    {
                        w0 = text_width(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 78 * 1u) * 4) * 1u + (u32)off * 1u), -1);
                    }
                if (row == 0 || row == 1)
                    {
                        v = text_width(0x8011F6E8u, -1);
                        if (w1 < v)
                            {
                                w1 = text_width(0x8011F6ECu, -1);
                            }
                    }
                else
                    if (row == 2)
                        {
                            for (i = 0; i != 14; i++)
                                {
                                    if (i < 12)
                                        {
                                            pp_call_v(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(_fp + 0), pp_ai(pp_ld_u32(0x80110030u + (u32)i * 4u)));
                                        }
                                    else
                                        if (i == 12)
                                            {
                                                pp_call_v(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(_fp + 0), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 136 * 1u)));
                                            }
                                        else
                                            if (i == 13)
                                                {
                                                    pp_call_v(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(_fp + 0), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 32 * 1u) * 4u)));
                                                }
                                    for (p = _fp + 0; (c = pp_ld_u8(p)) != 0; p++)
                                        {
                                            if (c >= 97 && c < 123)
                                                {
                                                    pp_st_u8(p, (u8)(c ^ 32));
                                                }
                                            else
                                                {
                                                    pp_st_u8(p, c);
                                                }
                                        }
                                    v = text_width(_fp + 0, -1);
                                    if (w1 < v)
                                        {
                                            w1 = text_width(_fp + 0, -1);
                                        }
                                }
                        }
                    else
                        if (row == 3)
                            {
                                v = text_width(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 80 * 1u) * 4u), -1);
                                if (w1 < v)
                                    {
                                        w1 = text_width(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 80 * 1u) * 4u), -1);
                                    }
                                v = text_width(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 80 * 1u) + 1) * 4u), -1);
                                if (w1 < v)
                                    {
                                        w1 = text_width(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 80 * 1u) + 1) * 4u), -1);
                                    }
                            }
                count++;
                off = off + 4;
                row++;
            }
        while (row != 4);
        pp_st_s32(0x80110650u + 1 * 4u, (s32)(w0 + w1 + 10));
        pp_st_s32(0x80110650u + 2 * 4u, (s32)((u32)text_line_height() * (u32)count));
        pp_st_s32(0x80110650u + 0 * 4u, 160 - pp_div_s32(pp_ld_s32(0x80110650u + 1 * 4u), 2));
        pp_st_s32(0x80110650u + 3 * 4u, (s32)((u32)pp_ld_s32(0x80110650u + 0 * 4u) + w0 + 5));
    }
}

PPRet pp_thunk_audio_options_layout_measure(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_layout_measure();
    return r;
}
const PPPortInfo pp_info_audio_options_layout_measure = { "audio_options_layout_measure", 0x800D6E7Cu, "", 'v', 32, pp_thunk_audio_options_layout_measure, 'g' };
