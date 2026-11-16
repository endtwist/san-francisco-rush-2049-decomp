/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_trigger_check
 *   ROM addr : 0x800C4200   size: 1232 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/func_800AD4C8/camera_trigger_check.c (byte-matched; lock src/blob/groups/func_800AD4C8/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_trigger_check.c (see docs/058). */
#include "pp_rt.h"

u32 pp_camera_trigger_check(u32 pos, u32 out, u32 mat);

/* NOTE: camera_trigger_check.list: ROM stack slot 172(sp) of the 320-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: camera_trigger_check.pt: ROM stack slot 244(sp) of the 320-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: camera_trigger_check.h: ROM stack slot 264(sp) of the 320-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: camera_trigger_check.quad: ROM stack slot 274(sp) of the 320-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: camera_trigger_check.idx: ROM stack slot 278(sp) of the 320-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: camera_trigger_check.m: ROM stack slot 284(sp) of the 320-byte frame (data/romslots.txt, verified in retail code) */

/* camera_trigger_check @ 0x800C4200: mechanically ported by port.py */
u32 pp_camera_trigger_check(u32 pos, u32 out, u32 mat)
{
    PP_FRAME(_fp, 320);
    u32 _fp_rom = _fp + 0;   /* the ROM's 320-byte frame (data/romslots.txt) */
    {
        u32 i;
        u16 bestIdx;
        u8 n;
        u32 node;
        u32 off;
        u32 p;
        f32 bestAbs;
        f32 bestH;
        u32 poly;
        u32 best;
        s32 tries;
        f32 x;
        f32 z;
        (best = (u32)(((u32)((((u32)(0)))))));
        (tries = (s32)(0));
again:
        if (((pp_ld_f32((pos + (u32)(0) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32((pos + (u32)(0) * 4u))))) != pp_ld_f32((pos + (u32)(0) * 4u)))))
            {
                (x = (f32)((pp_ld_f32((pos + (u32)(0) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (x = (f32)(pp_ld_f32((pos + (u32)(0) * 4u))));
            }
        if (((pp_ld_f32((pos + (u32)(2) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32((pos + (u32)(2) * 4u))))) != pp_ld_f32((pos + (u32)(2) * 4u)))))
            {
                (z = (f32)((pp_ld_f32((pos + (u32)(2) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (z = (f32)(pp_ld_f32((pos + (u32)(2) * 4u))));
            }
        (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)(pp_f2i_s32(x))))), pp_ai((u32)(((s16)(pp_f2i_s32(z))))), pp_ai((u32)((_fp_rom + 274))))))));
        if ((node != ((u32)((((u32)(0)))))))
            {
                (off = (u32)(((u32)(pp_ld_u16(((node + 12 /*QNode.child*/) + (u32)(pp_ld_s16((_fp_rom + 274))) * 2u))))));
                if ((((s32)(pp_ld_u8((node + 3 /*QNode.mask*/)))) & ((16 << ((((s32)(pp_ld_s16((_fp_rom + 274))))) & 31)))))
                    {
                        (off = (u32)((u32)off | (u32)(((u32)(65536)))));
                    }
                if ((off != ((u32)(0))))
                    {
                        (p = (u32)(((u32)(pp_ld_u32(0x80152460u)) + (u32)(off) * 1u)));
                        (bestH = (f32)(((f32)(250))));
                        (n = (u8)(pp_ld_u8((p++))));
                        (bestAbs = (f32)(0x1.f400000000000p+7f));
                        pp_call_v(0x800ADCE0u, "iiii", "func_800ADCE0", 4, pp_ai((u32)(p)), pp_ai((u32)(((s32)(n)))), pp_ai((u32)((_fp_rom + 172))), pp_ai((u32)(((u32)((-1))))));
                        for ((i = (u32)(((u32)(0)))); (i < ((u32)(n))); (i++))
                            {
                                (poly = (u32)((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((_fp_rom + 172) + (u32)(i) * 2u))) * 24u)));
                                if ((((((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 5) || (((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 6)) || (((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 15)))
                                    {
                                        continue;
                                    }
                                pp_st_f32((_fp_rom + 264), bestAbs);
                                if ((((s32)(((s16)pp_call_i(0x800C3AD0u, "iiiiiiif", "func_800C3AD0", 8, pp_ai((u32)(poly)), pp_ai((u32)(pos)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)((_fp_rom + 244))), pp_ai((u32)((_fp_rom + 264))), pp_ai((u32)(((u32)((_fp_rom + 278))))), pp_ai((u32)(((u32)((_fp_rom + 284))))), pp_af((-0x1.4000000000000p+4f)))))) != 0))
                                    {
                                        if ((fabsf(pp_ld_f32((_fp_rom + 264))) < bestAbs))
                                            {
                                                (best = (u32)(poly));
                                                (bestIdx = (u16)(pp_ld_u16((_fp_rom + 278))));
                                                (bestAbs = (f32)(fabsf(pp_ld_f32((_fp_rom + 264)))));
                                                (bestH = (f32)(pp_ld_f32((_fp_rom + 264))));
                                                pp_st_f32((out + (u32)(0) * 4u), pp_ld_f32(((_fp_rom + 244) + (u32)(0) * 4u)));
                                                pp_st_f32((out + (u32)(1) * 4u), pp_ld_f32(((_fp_rom + 244) + (u32)(1) * 4u)));
                                                pp_st_f32((out + (u32)(2) * 4u), pp_ld_f32(((_fp_rom + 244) + (u32)(2) * 4u)));
                                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((_fp_rom + 284))))), pp_ai((u32)(((u32)(mat)))));
                                            }
                                    }
                            }
                        if ((bestAbs != 0x1.f400000000000p+7f))
                            {
                                if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 8192))
                                    {
                                        pp_call_v(0x800AD128u, "iiiiif", "steering_sensitivity", 6, pp_ai((u32)(((s32)(best)))), pp_ai((u32)(bestIdx)), pp_ai((u32)(pos)), pp_ai((u32)(out)), pp_ai((u32)(mat)), pp_af(0x1.f400000000000p+7f));
                                        if ((pp_ld_f32((out + (u32)(1) * 4u)) < (-0x1.4000000000000p+2f)))
                                            {
                                                goto fail;
                                            }
                                        pp_st_f32(((_fp_rom + 244) + (u32)(0) * 4u), (pp_ld_f32(((mat + (u32)(1) * 12u) + (u32)(0) * 4u)) * (-pp_ld_f32((out + (u32)(1) * 4u)))));
                                        pp_st_f32(((_fp_rom + 244) + (u32)(1) * 4u), (pp_ld_f32(((mat + (u32)(1) * 12u) + (u32)(1) * 4u)) * (-pp_ld_f32((out + (u32)(1) * 4u)))));
                                        pp_st_f32(((_fp_rom + 244) + (u32)(2) * 4u), (pp_ld_f32(((mat + (u32)(1) * 12u) + (u32)(2) * 4u)) * (-pp_ld_f32((out + (u32)(1) * 4u)))));
                                    }
                                else
                                    {
                                        if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 4096))
                                            {
                                                pp_call_v(0x800ACC18u, "iiiii", "traction_control", 5, pp_ai((u32)(((s32)(best)))), pp_ai((u32)(bestIdx)), pp_ai((u32)(pos)), pp_ai((u32)(out)), pp_ai((u32)(mat)));
                                                pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((mat + (u32)(0) * 12u))));
                                                pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((mat + (u32)(1) * 12u))));
                                                pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((mat + (u32)(2) * 12u))));
                                            }
                                        pp_st_f32(((_fp_rom + 244) + (u32)(0) * 4u), (pp_ld_f32(((mat + (u32)(1) * 12u) + (u32)(0) * 4u)) * (-bestH)));
                                        pp_st_f32(((_fp_rom + 244) + (u32)(1) * 4u), (pp_ld_f32(((mat + (u32)(1) * 12u) + (u32)(1) * 4u)) * (-bestH)));
                                        pp_st_f32(((_fp_rom + 244) + (u32)(2) * 4u), (pp_ld_f32(((mat + (u32)(1) * 12u) + (u32)(2) * 4u)) * (-bestH)));
                                    }
                                pp_st_f32((out + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) + pp_ld_f32(((_fp_rom + 244) + (u32)(0) * 4u))));
                                pp_st_f32((out + (u32)(1) * 4u), (pp_ld_f32((pos + (u32)(1) * 4u)) + pp_ld_f32(((_fp_rom + 244) + (u32)(1) * 4u))));
                                pp_st_f32((out + (u32)(2) * 4u), (pp_ld_f32((pos + (u32)(2) * 4u)) + pp_ld_f32(((_fp_rom + 244) + (u32)(2) * 4u))));
                                return best;
                            }
                    }
            }
fail:
        if ((tries == 0))
            {
                (tries = (s32)(1));
                ({ u32 _t1 = (pos + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(0x1.0000000000000p+0f))); });
                goto again;
            }
        if ((tries == 1))
            {
                (tries = (s32)(2));
                ({ u32 _t2 = (pos + (u32)(0) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)(0x1.0000000000000p+0f))); });
                ({ u32 _t3 = (pos + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(0x1.0000000000000p+0f))); });
                goto again;
            }
        if ((tries == 2))
            {
                (tries = (s32)(3));
                ({ u32 _t4 = (pos + (u32)(2) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) - (f32)(0x1.0000000000000p+1f))); });
                goto again;
            }
        return ((u32)((((u32)(0)))));
    }
}

PPRet pp_thunk_camera_trigger_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_camera_trigger_check((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_camera_trigger_check = { "camera_trigger_check", 0x800C4200u, "iii", 'i', 32, pp_thunk_camera_trigger_check, 'g' };
