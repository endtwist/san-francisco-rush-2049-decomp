/*
 * lang_text_parse — sets up the language text tables from the loaded language resource.
 *
 * Gets the resource data (slot value of 0x80140AF0) and fills the text context at 0x8017A4E0 with six tables in order: counts and pointers for tables 0, 1, 2, 3, 4, 5, each count read from the data and the
 * pointer table following it. The pointers of tables 0, 2 and 5 are relocated by adding the data base address.
 *
 * ROM: 0x800A4E58 (444 bytes)
 */
#include "pp_rt.h"

void pp_lang_text_parse(void);

void pp_lang_text_parse(void)
{
    {
        u32 base;
        u32 p;
        s32 i;
        base = pp_call_i(0x80096298u, "i", "res_slot_data_get", 1, pp_ai((u32)pp_ld_s32(0x80140AF0u)));
        p = base;
        pp_st_u16(0x8017A4E0u + 0 /*.count0*/, (u16)pp_ld_u32(({ u32 _o = p; p += 4u; _o; })));
        pp_st_u32(0x8017A4E0u + 4 /*.ptrs0*/, p);
        p += (u32)(s32)pp_ld_u16(0x8017A4E0u + 0 /*.count0*/) * 4u;
        pp_st_u16(0x8017A4E0u + 8 /*.count1*/, (u16)pp_ld_u32(({ u32 _o = p; p += 4u; _o; })));
        pp_st_u32(0x8017A4E0u + 12 /*.data1*/, p);
        p = p + (u32)((pp_ld_u16(0x8017A4E0u + 8 /*.count1*/) + 1) & ~1) * 2u;
        pp_st_u16(0x8017A4E0u + 10 /*.count2*/, (u16)pp_ld_u32(({ u32 _o = p; p += 4u; _o; })));
        pp_st_u32(0x8017A4E0u + 16 /*.ptrs2*/, p);
        p += (u32)(s32)pp_ld_u16(0x8017A4E0u + 10 /*.count2*/) * 4u;
        pp_st_u16(0x8017A4E0u + 20 /*.count3*/, (u16)pp_ld_u32(({ u32 _o = p; p += 4u; _o; })));
        pp_st_u32(0x8017A4E0u + 28 /*.data3*/, p);
        p = p + (u32)((pp_ld_u16(0x8017A4E0u + 20 /*.count3*/) + 1) & ~1) * 2u;
        pp_st_u16(0x8017A4E0u + 22 /*.count4*/, (u16)pp_ld_u32(({ u32 _o = p; p += 4u; _o; })));
        pp_st_u32(0x8017A4E0u + 32 /*.data4*/, p);
        p = p + (u32)((pp_ld_u16(0x8017A4E0u + 22 /*.count4*/) + 1) & ~1) * 2u;
        pp_st_u16(0x8017A4E0u + 24 /*.count5*/, (u16)pp_ld_u32(({ u32 _o = p; p += 4u; _o; })));
        pp_st_u32(0x8017A4E0u + 36 /*.ptrs5*/, p);
        for (i = 0; i < pp_ld_u16(0x8017A4E0u + 0 /*.count0*/); i++)
            {
                ({ u32 _t1 = pp_ld_u32(0x8017A4E0u + 4 /*.ptrs0*/) + (u32)i * 4u; pp_st_u32(_t1, pp_ld_u32(_t1) + base); });
            }
        for (i = 0; i < pp_ld_u16(0x8017A4E0u + 10 /*.count2*/); i++)
            {
                ({ u32 _t2 = pp_ld_u32(0x8017A4E0u + 16 /*.ptrs2*/) + (u32)i * 4u; pp_st_u32(_t2, pp_ld_u32(_t2) + base); });
            }
        for (i = 0; i < pp_ld_u16(0x8017A4E0u + 24 /*.count5*/); i++)
            {
                ({ u32 _t3 = pp_ld_u32(0x8017A4E0u + 36 /*.ptrs5*/) + (u32)i * 4u; pp_st_u32(_t3, pp_ld_u32(_t3) + base); });
            }
    }
}

PPRet pp_thunk_lang_text_parse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_text_parse();
    return r;
}
const PPPortInfo pp_info_lang_text_parse = { "lang_text_parse", 0x800A4E58u, "", 'v', 32, pp_thunk_lang_text_parse, 'g' };
