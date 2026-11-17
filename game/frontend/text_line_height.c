/*
 * text_line_height — returns the line height of the current font.
 *
 * Byte +2 plus byte +3 of the font record (0x801497F0) plus the signed byte 0x80149B60.
 *
 * ROM: 0x800B3F50 (84 bytes)
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 a, s32 b, s32 c);
static void pp_text_font_tables_refresh(s32 force);
s16 pp_text_line_height(void);

static
void pp_res_debug_hook(s32 a, s32 b, s32 c)
{
    {
        /* if (0) block dropped */
        if (c)
            {
            }
    }
}

static
void pp_text_font_tables_refresh(s32 force)
{
    {
        u32 b;
        u32 p;
        s32 i;
        u32 q;
        u32 r;
        s32 v;
        pp_res_debug_hook(pp_ld_s32(0x80149780u), 0, 0);
        b = pp_ld_u32(pp_ld_u32(0x80156D44u + (u32)pp_ld_s32(0x80149780u) * 20u + 0 /*.hdr*/) + 0 /*.bank*/);
        if (force || b != pp_ld_u32(0x801497F0u))
            {
                pp_st_u32(0x801497F0u, b);
                pp_st_u32(0x80149800u, b + 16 * 1u);
                p = b + 16 * 1u + (u32)(pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 12) * 1u;
                if (pp_ld_u8(pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/) != 0)
                    {
                        for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                            {
                                pp_st_u32(pp_ld_u32(0x80149800u) + (u32)i * 12u + 0 /*.ptr*/, p);
                                p += (u32)(s32)pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 1u;
                            }
                    }
                for (q = 0x80149878u; q < 0x80149878u + 256 * 2u; ({ u32 _o = q; q += 2u; _o; }))
                    {
                        pp_st_s16(q, -1);
                    }
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                    {
                        pp_st_s16(0x80149878u + pp_ld_u8(pp_ld_u32(0x80149800u) + (u32)i * 12u + 4 /*.id*/) * 2u, (s16)i);
                    }
            }
        if (force)
            {
                v = pp_ld_s32(0x80151AE8u + (u32)pp_ld_s32(0x801497A4u) * 8u + 0 /*.first*/);
                r = 0x80149820u;
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/); i++)
                    {
                        pp_st_s32(({ u32 _o = r; r += 4u; _o; }), v);
                        v = v + 36;
                    }
                pp_st_s8(0x80149B60u, (s8)pp_ld_u8(pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/));
                pp_st_u8(0x80149B70u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/));
            }
        pp_st_s32(0x80149B08u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 4 : 3);
        pp_st_s32(0x80149B28u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 0 : 1);
    }
}

s16 pp_text_line_height(void)
{
    {
        u8 first;
        pp_text_font_tables_refresh(0);
        first = pp_ld_u8(pp_ld_u32(0x801497F0u) + 3 * 1u);
        pp_text_font_tables_refresh(0);
        return (s16)(pp_ld_s8(0x80149B60u) + pp_ld_u8(pp_ld_u32(0x801497F0u) + 2 * 1u) + first);
    }
}

PPRet pp_thunk_text_line_height(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_text_line_height();
    return r;
}
const PPPortInfo pp_info_text_line_height = { "text_line_height", 0x800B3F50u, "", 'i', 16, pp_thunk_text_line_height, 'g' };
