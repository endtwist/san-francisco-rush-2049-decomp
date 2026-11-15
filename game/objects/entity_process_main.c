/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : entity_process_main
 *   ROM addr : 0x8008D120   size: 1424 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w10a/entity_process_main/best.c:entity_process_main (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/entity_process_main.c. */
#include "pp_rt.h"

void pp_entity_process_main(u32 v, s16 op);

/* entity_process_main @ 0x8008D120: mechanically ported by port.py */
void pp_entity_process_main(u32 v, s16 op)
{
    PP_FRAME(_fp, 112);
    {
        f32 d1;
        f32 d2;
        f32 d3;
        f32 d4;
        s32 pad1;
        u32 poly;
        s16 i;
        s16 whl;
        s32 xlu;
        u32 car = (u32)((0x80152818u + (u32)(pp_ld_s16((v + 8 /*Visual.slot*/))) * 952u));
        u32 m = (u32)((0x8014A250u + (u32)(pp_ld_s16((v + 8 /*Visual.slot*/))) * 2056u));
        f32 wscale;
        f32 fscale;
        f32 bscale;
        f32 len;
        f32 offset;
        s32 body;
        u32 scale;
        if ((((s32)(op)) == 0))
            {
                if ((((s32)(pp_ld_s16((v + 6 /*Visual.objnum*/)))) >= 0))
                    {
                        pp_call_v(0x8008D0C0u, "i", "func_8008D0C0", 1, pp_ai((u32)((0x8015B268u + (u32)(pp_ld_s16((v + 6 /*Visual.objnum*/))) * 88u))));
                    }
                pp_st_u32((v + 20 /*Visual.func*/), ((u32)(0)));
                pp_st_s16((v + 6 /*Visual.objnum*/), ((s16)((-1))));
                return;
            }
        (d1 = (f32)((pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(3) * 4u)) - pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(1) * 4u)))));
        (offset = (f32)((pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(2) * 4u)) - pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(0) * 4u)))));
        (fscale = (f32)((pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(1) * 4u)) - pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(0) * 4u)))));
        (bscale = (f32)((pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(3) * 4u)) - pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(2) * 4u)))));
        if ((((((((((fabsf(d1) > ((f32)(20))) || (fabsf(offset) > ((f32)(20)))) || (fabsf(fscale) > ((f32)(20)))) || (fabsf(bscale) > ((f32)(20)))) || (((s32)(pp_ld_s8((car + 863 /*.unk35F*/)))) != 0)) || (((s32)(pp_ld_s16((m + 1732 /*.moving_state*/)))) > (-1))) || ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(8))))) || (((s32)(pp_ld_s8(0x80140418u))) != 0)) || ((s32)(pp_ld_s8((m + 2015 /*.hide_car*/))))))
            {
                (poly = (u32)((0x8015B268u + (u32)(pp_ld_s16((v + 6 /*Visual.objnum*/))) * 88u)));
                ({ u32 _t1 = (poly + 2 /*.flags*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) | (s32)(32768))); });
                return;
            }
        for ((d1 = (f32)(((f32)((i = (s16)(((s16)(0)))))))); (((s32)(i)) < 4); (i++))
            {
                (d1 = (f32)((f32)d1 + (f32)((pp_st_f32(((_fp + 96) + (u32)(i) * 4u), pp_ld_f32(((m + 1900 /*.airdist*/) + (u32)(i) * 4u)))))));
                if ((pp_ld_f32(((_fp + 96) + (u32)(i) * 4u)) < 0x0.0p+0f))
                    {
                        pp_st_f32(((_fp + 96) + (u32)(i) * 4u), 0x0.0p+0f);
                    }
            }
        (d1 = (f32)((f32)d1 * (f32)(0x1.0000000000000p-2f)));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 4); (i++))
            {
                (whl = (s16)(((s16)((((((s32)(i)) < 2)) ? ((s32)(i)) : (5 - ((s32)(i))))))));
                (offset = (f32)((((pp_ld_f32(((_fp + 96) + (u32)(whl) * 4u)) > 0x1.4000000000000p+3f)) ? 0x1.0000000000000p+1f : ((pp_ld_f32(((_fp + 96) + (u32)(whl) * 4u)) * 0x1.99999a0000000p-4f) + 0x1.0000000000000p+0f))));
                pp_st_f32((((_fp + 48) + (u32)(i) * 12u) + (u32)(0) * 4u), pp_ld_f32((((car + 116 /*.dr_tirepos*/) + (u32)(whl) * 12u) + (u32)(0) * 4u)));
                pp_st_f32((((_fp + 48) + (u32)(i) * 12u) + (u32)(1) * 4u), ((pp_ld_f32((((car + 116 /*.dr_tirepos*/) + (u32)(whl) * 12u) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 96) + (u32)(whl) * 4u))) + offset));
                pp_st_f32((((_fp + 48) + (u32)(i) * 12u) + (u32)(2) * 4u), pp_ld_f32((((car + 116 /*.dr_tirepos*/) + (u32)(whl) * 12u) + (u32)(2) * 4u)));
            }
        if ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(16))))
            {
                (body = (s32)(13));
            }
        else
            {
                (body = (s32)(((s32)(pp_ld_u8((m + 8 /*.body_type*/))))));
            }
        (scale = (u32)((0x8011F914u + (u32)(body) * 16u)));
        (fscale = (f32)(pp_ld_f32((scale + (u32)(0) * 4u))));
        (bscale = (f32)(pp_ld_f32((scale + (u32)(1) * 4u))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 3); (i++))
            {
                (len = (f32)((pp_ld_f32((((_fp + 48) + (u32)(0) * 12u) + (u32)(i) * 4u)) - pp_ld_f32((((_fp + 48) + (u32)(1) * 12u) + (u32)(i) * 4u)))));
                ({ u32 _t2 = (((_fp + 48) + (u32)(0) * 12u) + (u32)(i) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)((len * fscale)))); });
                ({ u32 _t3 = (((_fp + 48) + (u32)(1) * 12u) + (u32)(i) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)((len * fscale)))); });
                (len = (f32)((pp_ld_f32((((_fp + 48) + (u32)(3) * 12u) + (u32)(i) * 4u)) - pp_ld_f32((((_fp + 48) + (u32)(2) * 12u) + (u32)(i) * 4u)))));
                ({ u32 _t4 = (((_fp + 48) + (u32)(3) * 12u) + (u32)(i) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)((len * bscale)))); });
                ({ u32 _t5 = (((_fp + 48) + (u32)(2) * 12u) + (u32)(i) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) - (f32)((len * bscale)))); });
            }
        (fscale = (f32)(pp_ld_f32((scale + (u32)(2) * 4u))));
        (bscale = (f32)(pp_ld_f32((scale + (u32)(3) * 4u))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 3); (i++))
            {
                (len = (f32)((pp_ld_f32((((_fp + 48) + (u32)(0) * 12u) + (u32)(i) * 4u)) - pp_ld_f32((((_fp + 48) + (u32)(3) * 12u) + (u32)(i) * 4u)))));
                ({ u32 _t6 = (((_fp + 48) + (u32)(0) * 12u) + (u32)(i) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)((len * fscale)))); });
                ({ u32 _t7 = (((_fp + 48) + (u32)(3) * 12u) + (u32)(i) * 4u); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) - (f32)((len * bscale)))); });
                (len = (f32)((pp_ld_f32((((_fp + 48) + (u32)(1) * 12u) + (u32)(i) * 4u)) - pp_ld_f32((((_fp + 48) + (u32)(2) * 12u) + (u32)(i) * 4u)))));
                ({ u32 _t8 = (((_fp + 48) + (u32)(1) * 12u) + (u32)(i) * 4u); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) + (f32)((len * fscale)))); });
                ({ u32 _t9 = (((_fp + 48) + (u32)(2) * 12u) + (u32)(i) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) - (f32)((len * bscale)))); });
            }
        ({ u32 _t10 = ((0x8015B268u + (u32)(pp_ld_s16((v + 6 /*Visual.objnum*/))) * 88u) + 2 /*.flags*/); pp_st_u16(_t10, (u16)((s32)pp_ld_u16(_t10) & (s32)(32767))); });
        pp_st_u8((0x8011AD8Cu + (u32)(3) * 1u), pp_f2i_u8((0x1.fe00000000000p+7f - ((((((d1 * 0x1.0000000000000p+3f)) < (0x1.4000000000000p+4f))) ? (0x1.4000000000000p+4f) : ((((((d1 * 0x1.0000000000000p+3f)) > (0x1.fe00000000000p+7f))) ? (0x1.fe00000000000p+7f) : ((d1 * 0x1.0000000000000p+3f)))))))));
        if ((((s32)(pp_ld_u8((0x8011AD8Cu + (u32)(3) * 1u)))) > 192))
            {
                pp_st_u8((0x8011AD8Cu + (u32)(3) * 1u), ((u8)(192)));
            }
        (i = (s16)(((s16)(pp_ld_s8((car + 860 /*.unk35C*/))))));
        if (((((s32)(i)) >= 0) && (((((s32)(pp_ld_s8((car + 861 /*.unk35D*/)))) == 0) || (((s32)(pp_ld_s8((car + 861 /*.unk35D*/)))) == 1)))))
            {
                (poly = (u32)((0x8015B268u + (u32)(pp_ld_s16((v + 6 /*Visual.objnum*/))) * 88u)));
                (i = (s16)(((s16)((~((1 << ((s32)(i)))))))));
                pp_st_u16((poly + 2 /*.flags*/), ((u16)((((s32)(i)) & ((s32)(pp_ld_u16((poly + 2 /*.flags*/))))))));
            }
        else
            {
                ({ u32 _t11 = ((0x8015B268u + (u32)(pp_ld_s16((v + 6 /*Visual.objnum*/))) * 88u) + 2 /*.flags*/); pp_st_u16(_t11, (u16)((s32)pp_ld_u16(_t11) | (s32)(15))); });
            }
        if ((scale == ((u32)(0))))
            ;
        pp_call_v(0x8008C074u, "iiiiiii", "func_8008C074", 7, pp_ai((u32)((0x8015B268u + (u32)(pp_ld_s16((v + 6 /*Visual.objnum*/))) * 88u))), pp_ai((u32)(4)), pp_ai((u32)((_fp + 48))), pp_ai((u32)(((u16)(0)))), pp_ai((u32)(0x8011AD8Cu)), pp_ai((u32)(((u16)(0)))), pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_entity_process_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_process_main((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_process_main = { "entity_process_main", 0x8008D120u, "ii", 'v', 32, pp_thunk_entity_process_main, 'g' };
