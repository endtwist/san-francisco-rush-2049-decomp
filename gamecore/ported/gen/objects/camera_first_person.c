/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_first_person
 *   ROM addr : 0x800BF838   size: 944 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_first_person/camera_first_person.c (byte-matched; lock src/blob/groups/frontier_camera_first_person/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_first_person.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_first_person(s32 tag, u32 origin, u32 m1, u32 m2);
static void pp_func_800AD650(u32 p, u32 o);

/* camera_first_person @ 0x800BF838: mechanically ported by port.py */
void pp_camera_first_person(s32 tag, u32 origin, u32 m1, u32 m2)
{
    PP_FRAME(_fp, 112);
    {
        s32 unused0;
        s32 unused1;
        s32 unused2;
        u32 item;
        u32 out;
        u32 pt;
        u32 i;
        s32 count;
        (count = (s32)(0));
        (item = (u32)(pp_ld_u32(0x801525ECu)));
        for ((i = (u32)(((u32)(0)))); (i < ((u32)(pp_ld_u16(0x8015267Cu)))); ((i++), ({ u32 _o = item; item += 32u; _o; })))
            {
                if ((tag == ((s32)(pp_ld_u16((item + 0 /*Item.tag*/))))))
                    {
                        (count++);
                        pp_func_800AD650((item + 4 /*Item.rot*/), ((u32)((_fp + 36))));
                        pp_call_v(0x800BF780u, "iii", "func_800BF780", 3, pp_ai((u32)(m1)), pp_ai((u32)((_fp + 36))), pp_ai((u32)((_fp + 72))));
                        pp_call_v(0x800BF780u, "iii", "func_800BF780", 3, pp_ai((u32)(m2)), pp_ai((u32)((_fp + 72))), pp_ai((u32)((_fp + 36))));
                        (out = (u32)(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16((item + 2 /*Item.matrix*/))) * 24u) + 4 /*OutMatrix.rot*/)));
                        pp_st_s16((out + (u32)(0) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(0) * 12u) + (u32)(0) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(1) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(0) * 12u) + (u32)(1) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(2) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(0) * 12u) + (u32)(2) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(3) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(1) * 12u) + (u32)(0) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(4) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(1) * 12u) + (u32)(1) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(5) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(1) * 12u) + (u32)(2) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(6) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(2) * 12u) + (u32)(0) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(7) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(2) * 12u) + (u32)(1) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_s16((out + (u32)(8) * 2u), pp_f2i_s16((pp_ld_f32((((_fp + 36) + (u32)(2) * 12u) + (u32)(2) * 4u)) * 0x1.0000000000000p+14f)));
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (((f32)(((((((s32)(pp_ld_s16(((item + 24 /*Item.pos*/) + (u32)(0) * 2u)))) << 5)) + ((((((s32)(pp_ld_u16((item + 30 /*Item.frac*/)))) & 31744)) >> 10)))))) * 0x1.0000000000000p-5f));
                        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (((f32)(((((((s32)(pp_ld_s16(((item + 24 /*Item.pos*/) + (u32)(1) * 2u)))) << 5)) + ((((((s32)(pp_ld_u16((item + 30 /*Item.frac*/)))) & 992)) >> 5)))))) * 0x1.0000000000000p-5f));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (((f32)(((((((s32)(pp_ld_s16(((item + 24 /*Item.pos*/) + (u32)(2) * 2u)))) << 5)) + ((((s32)(pp_ld_u16((item + 30 /*Item.frac*/)))) & 31)))))) * 0x1.0000000000000p-5f));
                        pp_st_f32(((_fp + 24) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) - pp_ld_f32((origin + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 24) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)) - pp_ld_f32((origin + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 24) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) - pp_ld_f32((origin + (u32)(2) * 4u))));
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 24))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((u32)(m1)))));
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 24))), pp_ai((u32)(((u32)(m2)))));
                        {
                            pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 24) + (u32)(0) * 4u)) + pp_ld_f32((origin + (u32)(0) * 4u))));
                            pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 24) + (u32)(1) * 4u)) + pp_ld_f32((origin + (u32)(1) * 4u))));
                            pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 24) + (u32)(2) * 4u)) + pp_ld_f32((origin + (u32)(2) * 4u))));
                        }
                        ;
                        pp_st_s32(((_fp + 0) + (u32)(0) * 4u), pp_f2i_s32((pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) * 0x1.0000000000000p+5f)));
                        pp_st_s32(((_fp + 0) + (u32)(1) * 4u), pp_f2i_s32((pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)) * 0x1.0000000000000p+5f)));
                        pp_st_s32(((_fp + 0) + (u32)(2) * 4u), pp_f2i_s32((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) * 0x1.0000000000000p+5f)));
                        (pt = (u32)((pp_ld_u32(0x8015201Cu) + (u32)(pp_ld_u16((item + 22 /*Item.point*/))) * 8u)));
                        pp_st_u16((pt + 6 /*OutPoint.frac*/), ((u16)((((((((pp_ld_s32(((_fp + 0) + (u32)(0) * 4u)) & 31)) << 10)) + ((((pp_ld_s32(((_fp + 0) + (u32)(1) * 4u)) & 31)) << 5)))) + ((pp_ld_s32(((_fp + 0) + (u32)(2) * 4u)) & 31))))));
                        pp_st_s16(((pt + 0 /*OutPoint.pos*/) + (u32)(0) * 2u), ((s16)((pp_ld_s32(((_fp + 0) + (u32)(0) * 4u)) >> 5))));
                        pp_st_s16(((pt + 0 /*OutPoint.pos*/) + (u32)(1) * 2u), ((s16)((pp_ld_s32(((_fp + 0) + (u32)(1) * 4u)) >> 5))));
                        pp_st_s16(((pt + 0 /*OutPoint.pos*/) + (u32)(2) * 2u), ((s16)((pp_ld_s32(((_fp + 0) + (u32)(2) * 4u)) >> 5))));
                    }
            }
        if ((count == 0))
            {
            }
    }
}

PPRet pp_thunk_camera_first_person(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_first_person((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_camera_first_person = { "camera_first_person", 0x800BF838u, "iiii", 'v', 32, pp_thunk_camera_first_person, 'g' };

static /* func_800AD650 @ 0x800AD650: mechanically ported by port.py */
void pp_func_800AD650(u32 p, u32 o)
{
    {
        pp_st_f32((o + (u32)(0) * 4u), (((f32)(pp_ld_s16((p + (u32)(0) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(1) * 4u), (((f32)(pp_ld_s16((p + (u32)(1) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(2) * 4u), (((f32)(pp_ld_s16((p + (u32)(2) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(3) * 4u), (((f32)(pp_ld_s16((p + (u32)(3) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(4) * 4u), (((f32)(pp_ld_s16((p + (u32)(4) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(5) * 4u), (((f32)(pp_ld_s16((p + (u32)(5) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(6) * 4u), (((f32)(pp_ld_s16((p + (u32)(6) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(7) * 4u), (((f32)(pp_ld_s16((p + (u32)(7) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(8) * 4u), (((f32)(pp_ld_s16((p + (u32)(8) * 2u)))) * 0x1.0000000000000p-14f));
    }
}
