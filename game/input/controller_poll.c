/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : controller_poll
 *   ROM addr : 0x800C95DC   size: 928 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/controller_poll/group.c : controller_poll (draft_c, whole)
 *   oracle   : PASS 46/46 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_controller_poll(void);
static f32 pp_func_800C9590(f32 range, f32 calib, s32 raw);

/* controller_poll @ 0x800C95DC: mechanically ported by port.py */
void pp_controller_poll(void)
{
    {
        s32 i;
        s32 b;
        s32 held;
        u32 mask;
        s32 connected;
        f32 repeat;
        f32 x;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        if ((((s32)(pp_ld_s8(((u32)(0x8011195Cu))))) != 0))
            {
                pp_st_s8(((u32)(0x8011195Cu)), ((s8)(0)));
                pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
            }
        pp_st_s32(0x80156944u, 0);
        pp_st_s32(0x80149784u, 0);
        pp_st_s32(0x8015694Cu, 0);
        if ((((s32)(pp_ld_u8(((u32)(0x80111960u))))) != 0))
            {
                ({ u32 _t1 = ((u32)(0x80111960u)); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o - 1); pp_st_u8(_t1, _n); _o; });
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u), 0);
                        pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), 0x0.0p+0f);
                        pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 0 /*.unk0*/), 0x0.0p+0f);
                        pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                        pp_st_s32((0x80156978u + (u32)(i) * 4u), 0);
                        pp_st_s32((0x80156998u + (u32)(i) * 4u), 0);
                    }
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                return;
            }
        (repeat = (f32)(pp_ld_f32(0x80123F94u)));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (x = (f32)(pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))))));
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(1) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(1) * 1u))))));
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 0 /*.unk0*/), x);
                pp_st_s32((0x80156978u + (u32)(i) * 4u), pp_ld_s32(((((u32)(0x80149B30u))) + (u32)(i) * 4u)));
                (held = (s32)(pp_ld_s32((0x80156978u + (u32)(i) * 4u))));
                pp_st_s32((0x80156998u + (u32)(i) * 4u), pp_ld_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u)));
                pp_st_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u), 0);
                pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                if ((held != 0))
                    {
                        pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
                    }
                (connected = (s32)(((s32)(pp_ld_s8((0x80149B64u + (u32)(i) * 1u))))));
                if (connected)
                    {
                        ({ u32 _t2 = 0x8015694Cu; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(pp_ld_s32((0x80156998u + (u32)(i) * 4u))))); });
                        ({ u32 _t3 = 0x80156944u; pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) | (s32)(held))); });
                    }
                for ((b = (s32)(0)); (b < 32); (b++))
                    {
                        if ((b != 0))
                            {
                                (mask = (u32)(((u32)((1 << b)))));
                                if ((((u32)(held)) & mask))
                                    {
                                        if (((pp_ld_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u)) == ((u32)(0))) || (((u32)(pp_f2i_s32(((repeat * pp_ld_f32(0x8002AFB4u)))))) < (((u32)(pp_ld_s32(0x8002EB64u))) - pp_ld_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u))))))
                                            {
                                                ({ u32 _t4 = (0x80143A00u + (u32)(i) * 4u); pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) | (u32)(mask))); });
                                                pp_st_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u), ((u32)(pp_ld_s32(0x8002EB64u))));
                                            }
                                    }
                                else
                                    {
                                        pp_st_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u), ((u32)(0)));
                                    }
                            }
                    }
                if (connected)
                    {
                        ({ u32 _t5 = 0x80149784u; pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) | (s32)(pp_ld_s32((0x80143A00u + (u32)(i) * 4u))))); });
                    }
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_controller_poll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_poll();
    return r;
}
const PPPortInfo pp_info_controller_poll = { "controller_poll", 0x800C95DCu, "", 'v', 32, pp_thunk_controller_poll, 'g' };

static /* func_800C9590 @ 0x800C9590: mechanically ported by port.py */
f32 pp_func_800C9590(f32 range, f32 calib, s32 raw)
{
    {
        f32 v;
        (v = (f32)((((((f32)(raw)) * range)) / calib)));
        if ((v < (-range)))
            {
                (v = (f32)((-range)));
            }
        else
            if ((range < v))
                {
                    (v = (f32)(range));
                }
        return v;
    }
}
