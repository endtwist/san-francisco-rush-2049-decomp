/*
 * text_line_spacing_set — sets the text drawer's second spacing byte (0x80149B60).
 *
 * With a >= 0 it stores a in the byte; with a < 0 it reloads the current font from its
 * resource slot (the file's private copy of that reload) and stores the font header's byte +4
 * instead. The text drawer passes the byte to the display as command 1, next to the
 * character spacing set by text_char_spacing_set. The file also holds private copies of the
 * reload (ROM 0x800B3D18), the slot-data lookup (0x80096298) and an empty debug hook (0x80096288).
 *
 * ROM: 0x800ED7B4 (80 bytes)  text_line_spacing_set
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
static u32 pp_res_slot_data_get(s32 index);
static void pp_text_font_tables_refresh(s32 force);
void pp_text_line_spacing_set(s16 a);

static /* res_debug_hook @ 0x80096288 */
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2)
{
    {
        s32 t;
        if (arg0)
            {
            }
        if (arg1)
            {
            }
        t = !arg2;
        if (arg2 != 0)
            {
                if (t)
                    {
                    }
                if (t)
                    {
                    }
            }
        if (t)
            {
            }
        /* if (0) block dropped */
    }
}

static /* res_slot_data_get @ 0x80096298 */
u32 pp_res_slot_data_get(s32 index)
{
    {
        pp_res_debug_hook(index, 0, 0);
        return pp_ld_u32(0x80156D38u + (u32)index * 20u + 12 /*ResSlot.data*/);
    }
}

static /* text_font_tables_refresh @ 0x800B3D18: reloads the current text font */
void pp_text_font_tables_refresh(s32 force)
{
    {
        u32 p;
        s32 i;
        p = pp_ld_u32(pp_res_slot_data_get(pp_ld_s32(0x80149780u)));
        if (force || p != pp_ld_u32(0x801497F0u))
            {
                pp_st_u32(0x801497F0u, p);
                p += 16 * 1u;
                pp_st_u32(0x80149800u, p);
                p += (u32)(pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 12) * 1u;
                if (pp_ld_u8(pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/) != 0)
                    {
                        for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                            {
                                pp_st_u32(pp_ld_u32(0x80149800u) + (u32)i * 12u + 0 /*.ptr*/, p);
                                p += (u32)(s32)pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 1u;
                            }
                    }
                for (i = 0; i < 256; i++)
                    {
                        pp_st_s16(0x80149878u + (u32)i * 2u, -1);
                    }
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                    {
                        pp_st_s16(0x80149878u + pp_ld_u8(pp_ld_u32(0x80149800u) + (u32)i * 12u + 4 /*.id*/) * 2u, (s16)i);
                    }
            }
        if (force)
            {
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/); i++)
                    {
                        pp_st_s32(0x80149820u + (u32)i * 4u, pp_ld_s32(0x80151AE8u + (u32)pp_ld_s32(0x801497A4u) * 8u + 0 /*.first*/) + i * 36);
                    }
                pp_st_u8(0x80149B60u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/));
                pp_st_u8(0x80149B70u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/));
            }
        pp_st_s32(0x80149B08u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 4 : 3);
        pp_st_s32(0x80149B28u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 0 : 1);
    }
}

/* text_line_spacing_set @ 0x800ED7B4 */
void pp_text_line_spacing_set(s16 a)
{
    {
        if (a < 0)
            {
                pp_text_font_tables_refresh(0);
                pp_st_u8(0x80149B60u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/));
            }
        else
            pp_st_u8(0x80149B60u, (u8)a);
    }
}

PPRet pp_thunk_text_line_spacing_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_line_spacing_set((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_line_spacing_set = { "text_line_spacing_set", 0x800ED7B4u, "i", 'v', 32, pp_thunk_text_line_spacing_set, 'g' };
