/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : lang_text_parse
 *   ROM addr : 0x800A4E58   size: 444 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/lang_text_parse.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/lang_text_parse.c (see docs/058). */
#include "pp_rt.h"

void pp_lang_text_parse(void);

/* lang_text_parse @ 0x800A4E58: mechanically ported by port.py */
void pp_lang_text_parse(void)
{
    {
        u32 base;
        u32 p;
        s32 i;
        base = pp_call_i(0x80096298u, "i", "slot_value_get", 1, pp_ai((u32)pp_ld_s32(0x80140AF0u)));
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
