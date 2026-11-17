/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_trigger_check
 *   ROM addr : 0x800C4200   size: 1232 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/race_frame_edge_near/camera_trigger_check.c (byte-matched; lock src/blob/groups/race_frame_edge_near/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/camera_trigger_check.c (see docs/058). */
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
        best = 0;
        tries = 0;
again:
        if (pp_ld_f32(pos + 0 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(pos + 0 * 4u)) != pp_ld_f32(pos + 0 * 4u))
            {
                x = pp_ld_f32(pos + 0 * 4u) - 1.0f;
            }
        else
            {
                x = pp_ld_f32(pos + 0 * 4u);
            }
        if (pp_ld_f32(pos + 2 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(pos + 2 * 4u)) != pp_ld_f32(pos + 2 * 4u))
            {
                z = pp_ld_f32(pos + 2 * 4u) - 1.0f;
            }
        else
            {
                z = pp_ld_f32(pos + 2 * 4u);
            }
        node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)pp_f2i_s32(x)), pp_ai((u32)(s16)pp_f2i_s32(z)), pp_ai(_fp_rom + 274));
        if (node != 0)
            {
                off = pp_ld_u16(node + 12 /*QNode.child*/ + (u32)pp_ld_s16(_fp_rom + 274) * 2u);
                if (pp_ld_u8(node + 3 /*QNode.mask*/) & (16 << (pp_ld_s16(_fp_rom + 274) & 31)))
                    {
                        off = off | 65536;
                    }
                if (off != 0)
                    {
                        p = pp_ld_u32(0x80152460u) + off * 1u;
                        bestH = (f32)250;
                        n = pp_ld_u8(p++);
                        bestAbs = 2.5e2f;
                        pp_call_v(0x800ADCE0u, "iiii", "trk_polylist_decode", 4, pp_ai(p), pp_ai((u32)(s32)n), pp_ai(_fp_rom + 172), pp_ai((u32)-1));
                        for (i = 0; i < n; i++)
                            {
                                poly = pp_ld_u32(0x801497F8u) + pp_ld_u16(_fp_rom + 172 + i * 2u) * 24u;
                                if ((pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 5 || (pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 6 || (pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 15)
                                    {
                                        continue;
                                    }
                                pp_st_f32(_fp_rom + 264, bestAbs);
                                if ((s16)pp_call_i(0x800C3AD0u, "iiiiiiif", "trk_poly_test", 8, pp_ai(poly), pp_ai(pos), pp_ai(0), pp_ai(_fp_rom + 244), pp_ai(_fp_rom + 264), pp_ai(_fp_rom + 278), pp_ai(_fp_rom + 284), pp_af(-2.0e1f)) != 0)
                                    {
                                        if (fabsf(pp_ld_f32(_fp_rom + 264)) < bestAbs)
                                            {
                                                best = poly;
                                                bestIdx = pp_ld_u16(_fp_rom + 278);
                                                bestAbs = fabsf(pp_ld_f32(_fp_rom + 264));
                                                bestH = pp_ld_f32(_fp_rom + 264);
                                                pp_st_f32(out + 0 * 4u, pp_ld_f32(_fp_rom + 244 + 0 * 4u));
                                                pp_st_f32(out + 1 * 4u, pp_ld_f32(_fp_rom + 244 + 1 * 4u));
                                                pp_st_f32(out + 2 * 4u, pp_ld_f32(_fp_rom + 244 + 2 * 4u));
                                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp_rom + 284), pp_ai(mat));
                                            }
                                    }
                            }
                        if (bestAbs != 2.5e2f)
                            {
                                if (pp_ld_u16(best + 0 /*Poly.type*/) & 8192)
                                    {
                                        pp_call_v(0x800AD128u, "iiiiif", "trk_road_tube", 6, pp_ai((u32)(s32)best), pp_ai(bestIdx), pp_ai(pos), pp_ai(out), pp_ai(mat), pp_af(2.5e2f));
                                        if (pp_ld_f32(out + 1 * 4u) < -5.0f)
                                            {
                                                goto fail;
                                            }
                                        pp_st_f32(_fp_rom + 244 + 0 * 4u, pp_ld_f32(mat + 1 * 12u + 0 * 4u) * -pp_ld_f32(out + 1 * 4u));
                                        pp_st_f32(_fp_rom + 244 + 1 * 4u, pp_ld_f32(mat + 1 * 12u + 1 * 4u) * -pp_ld_f32(out + 1 * 4u));
                                        pp_st_f32(_fp_rom + 244 + 2 * 4u, pp_ld_f32(mat + 1 * 12u + 2 * 4u) * -pp_ld_f32(out + 1 * 4u));
                                    }
                                else
                                    {
                                        if (pp_ld_u16(best + 0 /*Poly.type*/) & 4096)
                                            {
                                                pp_call_v(0x800ACC18u, "iiiii", "fPathInterp", 5, pp_ai((u32)(s32)best), pp_ai(bestIdx), pp_ai(pos), pp_ai(out), pp_ai(mat));
                                                pp_call_f(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(mat + 0 * 12u));
                                                pp_call_f(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(mat + 1 * 12u));
                                                pp_call_f(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(mat + 2 * 12u));
                                            }
                                        pp_st_f32(_fp_rom + 244 + 0 * 4u, pp_ld_f32(mat + 1 * 12u + 0 * 4u) * -bestH);
                                        pp_st_f32(_fp_rom + 244 + 1 * 4u, pp_ld_f32(mat + 1 * 12u + 1 * 4u) * -bestH);
                                        pp_st_f32(_fp_rom + 244 + 2 * 4u, pp_ld_f32(mat + 1 * 12u + 2 * 4u) * -bestH);
                                    }
                                pp_st_f32(out + 0 * 4u, pp_ld_f32(pos + 0 * 4u) + pp_ld_f32(_fp_rom + 244 + 0 * 4u));
                                pp_st_f32(out + 1 * 4u, pp_ld_f32(pos + 1 * 4u) + pp_ld_f32(_fp_rom + 244 + 1 * 4u));
                                pp_st_f32(out + 2 * 4u, pp_ld_f32(pos + 2 * 4u) + pp_ld_f32(_fp_rom + 244 + 2 * 4u));
                                return best;
                            }
                    }
            }
fail:
        if (tries == 0)
            {
                tries = 1;
                pp_st_f32(pos + 0 * 4u, pp_ld_f32(pos + 0 * 4u) + 1.0f);
                goto again;
            }
        if (tries == 1)
            {
                tries = 2;
                pp_st_f32(pos + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - 1.0f);
                pp_st_f32(pos + 2 * 4u, pp_ld_f32(pos + 2 * 4u) + 1.0f);
                goto again;
            }
        if (tries == 2)
            {
                tries = 3;
                pp_st_f32(pos + 2 * 4u, pp_ld_f32(pos + 2 * 4u) - 2.0f);
                goto again;
            }
        return 0;
    }
}

PPRet pp_thunk_camera_trigger_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_camera_trigger_check(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_camera_trigger_check = { "camera_trigger_check", 0x800C4200u, "iii", 'i', 32, pp_thunk_camera_trigger_check, 'g' };
