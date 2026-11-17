/*
 * text_font_tables_refresh — rebuilds the text font tables (the name does not
 * match).
 *
 * Despite the name this is font setup. The font data comes from the resource
 * slot whose index is in 0x80149780. If `force` is set or the data pointer
 * differs from the cached one (0x801497F0) the pointer is cached, the table of
 * 12-byte glyph records (16 bytes into the data, count in header byte +12) is
 * recorded at 0x80149800, per-glyph pointers are filled in when header byte
 * +10 is nonzero, and the 256 s16 at 0x80149878 (indexed by character code,
 * taken from record byte +4) are set to -1 and then to the glyph index. With
 * `force`, the header's texture count (+11) of 36-byte texture definitions
 * (from the bank given by 0x801497A4 in table 0x80151AE8) are listed at
 * 0x80149820, and header bytes +4 and +8 are copied to 0x80149B60 and
 * 0x80149B70. In every case 0x80149B08 is set to 4 (header mode +1 == 1) or 3
 * and 0x80149B28 to 0 or 1 accordingly.
 *
 * ROM: 0x800B3D18 (488 bytes)
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
static u32 pp_res_slot_data_get(s32 index);
void pp_text_font_tables_refresh(s32 force);

/* Empty hook called by res_slot_data_get (ROM 0x80096288). */
static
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
    }
}

/* Returns the data pointer (+12) of resource slot `index` in the table at 0x80156D38 (20-byte slots) (ROM 0x80096298). */
static
u32 pp_res_slot_data_get(s32 index)
{
    {
        pp_res_debug_hook(index, 0, 0);
        return pp_ld_u32(0x80156D38u + (u32)index * 20u + 12 /*ResSlot.data*/);
    }
}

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

PPRet pp_thunk_text_font_tables_refresh(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_font_tables_refresh((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_font_tables_refresh = { "text_font_tables_refresh", 0x800B3D18u, "i", 'v', 32, pp_thunk_text_font_tables_refresh, 'g' };
