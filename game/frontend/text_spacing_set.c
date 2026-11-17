/*
 * text_spacing_set — sets the letter spacing byte of the current font.
 *
 * Waits for the font setup, stores value in byte +9 of the font record (pointer 0x801497F0) and returns the old value.
 *
 * ROM: 0x800B41C0 (64 bytes)
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 a, s32 b, s32 c);
static void pp_text_font_tables_refresh(s32 force);
s8 pp_text_spacing_set(s8 value);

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

s8 pp_text_spacing_set(s8 value)
{
    {
        s8 old;
        pp_text_font_tables_refresh(0);
        old = pp_ld_s8(pp_ld_u32(0x801497F0u) + 9 /*Bank.f9*/);
        pp_st_s8(pp_ld_u32(0x801497F0u) + 9 /*Bank.f9*/, value);
        return old;
    }
}

PPRet pp_thunk_text_spacing_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_text_spacing_set((s8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_spacing_set = { "text_spacing_set", 0x800B41C0u, "i", 'i', 8, pp_thunk_text_spacing_set, 'g' };
