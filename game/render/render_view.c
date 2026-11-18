/*
 * render_view — draws one camera view into the display list.
 *
 * Arguments: view index and the eye record. Sets up the view and then
 * emits it in this order: the scenery cull for the view (0x8009EBC0); the
 * viewport (the camera's scale and translation, doubled and quadrupled for
 * the RSP) and the scissor from the camera record; fog colour and the
 * fog multiplier/offset from the camera's min and max; the projection
 * (guOrtho when the camera is orthographic, otherwise guPerspective with the
 * fov in degrees); the look-at matrix (flipped when 0x80140A04 is set, and
 * rebuilt from the camera when 0x80151AD8 is set), whose rotation is
 * also scaled by 0x801613B8 when that is not 1 and converted to a fixed-point
 * Mtx; and an identity matrix. The scene walk (0x8009DD88) then draws
 * the main scene root (0x8015B254), followed by the list of 88-byte
 * poly records at 0x8015B268 that are flagged for this view (flag bit 1<<view),
 * each emitted as a filled rectangle, a textured quad or a vertex list
 * according to its flags and the fog state, and finally the two extra scene
 * roots at 0x80124FCC and 0x80124FE2 (each with its own flag at
 * 0x80124FC4 / 0x80124FE0).
 *
 * ROM: 0x8009F058 (5228 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_render_view(s32 view, u32 eye);

void pp_render_view(s32 view, u32 eye)
{
    PP_FRAME(_fp, 56);
    {
        u32 vp = LD(gfx_frame.block) + 0 /*.vp*/ + (u32)view * 16u;
        u32 cam = 0x8017A510u + (u32)view * 72u;
        u32 poly;
        u16 ulx;
        u16 uly;
        u16 lrx;
        u16 lry;
        s32 mode;
        s32 fog;
        s32 depth;
        s32 i;
        rom_trk_scenery_cull(view, eye + 36 /*.pos*/, 0);
        rom_memcpy(vp, pp_ld_u32(cam + 0 /*.vp*/), 16u);
        pp_st_s16(vp + 0 /*.vp*/ + 0 /*.vscale*/ + 0 * 2u, (s16)(pp_f2i_s16(pp_ld_f32(cam + 36 /*.w*/)) * 2));
        pp_st_s16(vp + 0 /*.vp*/ + 0 /*.vscale*/ + 1 * 2u, (s16)(pp_f2i_s16(pp_ld_f32(cam + 40 /*.h*/)) * 2));
        pp_st_s16(vp + 0 /*.vp*/ + 8 /*.vtrans*/ + 0 * 2u, (s16)(pp_f2i_s16(pp_ld_f32(cam + 44 /*.x*/)) * 4));
        pp_st_s16(vp + 0 /*.vp*/ + 8 /*.vtrans*/ + 1 * 2u, (s16)(pp_f2i_s16(pp_ld_f32(cam + 48 /*.y*/)) * 4));
        ulx = pp_ld_u16(pp_ld_u32(cam + 4 /*.scissor*/) + 0 * 2u);
        uly = pp_ld_u16(pp_ld_u32(cam + 4 /*.scissor*/) + 1 * 2u);
        lrx = pp_ld_u16(pp_ld_u32(cam + 4 /*.scissor*/) + 2 * 2u);
        lry = pp_ld_u16(pp_ld_u32(cam + 4 /*.scissor*/) + 3 * 2u);
        {
            u32 _g = ({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(0, 8) & ((1 << 8) - 1)) << 8) | ((8 & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, LD(gfx_frame.block) + 0 /*.vp*/ + (u32)view * 16u);
        }
        ;
        {
            u32 _g = ({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        {
            u32 _g = ({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((237 & (u32)((1 << 8) - 1)) << 24) | (((u32)pp_f2i_s32((f32)ulx * 4.0f) & ((1 << 12) - 1)) << 12) | (((u32)pp_f2i_s32((f32)uly * 4.0f) & ((1 << 12) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((0 & (u32)((1 << 2) - 1)) << 24) | (((u32)pp_f2i_s32((f32)lrx * 4.0f) & ((1 << 12) - 1)) << 12) | (((u32)pp_f2i_s32((f32)lry * 4.0f) & ((1 << 12) - 1)) << 0));
        }
        ;
        {
            u32 _g = ({ u32 _t4 = 0x801497C8u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (248 & (u32)((1 << 8) - 1)) << 24);
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((pp_ld_u8(cam + 68 /*.fog*/ + 0 * 1u) & (u32)((1 << 8) - 1)) << 24) | ((pp_ld_u8(cam + 68 /*.fog*/ + 1 * 1u) & (u32)((1 << 8) - 1)) << 16) | ((pp_ld_u8(cam + 68 /*.fog*/ + 2 * 1u) & (u32)((1 << 8) - 1)) << 8) | ((pp_ld_u8(cam + 68 /*.fog*/ + 3 * 1u) & (u32)((1 << 8) - 1)) << 0));
        }
        ;
        {
            u32 _g = ({ u32 _t5 = 0x801497C8u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((8 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, (((u32)pp_div_s32(500 * 256, pp_ld_u16(cam + 66 /*.fogmax*/) - pp_ld_u16(cam + 64 /*.fogmin*/)) & ((1 << 16) - 1)) << 16) | (((u32)pp_div_s32((500 - pp_ld_u16(cam + 64 /*.fogmin*/)) * 256, pp_ld_u16(cam + 66 /*.fogmax*/) - pp_ld_u16(cam + 64 /*.fogmin*/)) & ((1 << 16) - 1)) << 0));
        }
        ;
        {
            u32 _g = ({ u32 _t6 = 0x801497C8u; u32 _o = pp_ld_u32(_t6); u32 _n = _o + 8; pp_st_u32(_t6, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 << 20);
        }
        ;
        {
            u32 _g = ({ u32 _t7 = 0x801497C8u; u32 _o = pp_ld_u32(_t7); u32 _n = _o + 8; pp_st_u32(_t7, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)0 & ((1 << 24) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 65536);
        }
        ;
        depth = -1;
        {
            u32 _g = ({ u32 _t8 = 0x801497C8u; u32 _o = pp_ld_u32(_t8); u32 _n = _o + 8; pp_st_u32(_t8, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 2);
        }
        ;
        if (LD(arr_8017A510, 4, ortho) != 1)
            {
                {
                    u32 _g = ({ u32 _t9 = 0x801497C8u; u32 _o = pp_ld_u32(_t9); u32 _n = _o + 8; pp_st_u32(_t9, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 14 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 2 << 14);
                }
                ;
                ST(arr_8017A510, 4, ortho, 1);
            }
        if (pp_ld_s32(cam + 8 /*.ortho*/))
            {
                s32 pad1;
                guOrtho(pp_ld_u32(0x8015B250u) + 128 /*.proj*/ + (u32)view * 64u, -pp_ld_f32(cam + 36 /*.w*/) * 0.5f, pp_ld_f32(cam + 36 /*.w*/) * 0.5f, -pp_ld_f32(cam + 40 /*.h*/) * 0.5f, pp_ld_f32(cam + 40 /*.h*/) * 0.5f, pp_ld_f32(cam + 56 /*.near*/) * 16.0f, pp_ld_f32(cam + 60 /*.far*/) * 16.0f, 1.0f);
            }
        else
            {
                guPerspective(pp_ld_u32(0x8015B250u) + 128 /*.proj*/ + (u32)view * 64u, _fp + 0, pp_ld_f32(cam + 16 /*.fov*/) * 57.295776f, pp_ld_f32(cam + 52 /*.aspect*/), pp_ld_f32(cam + 56 /*.near*/) * 16.0f, pp_ld_f32(cam + 60 /*.far*/) * 16.0f, 1.0f);
                {
                    u32 _g = ({ u32 _t10 = 0x801497C8u; u32 _o = pp_ld_u32(_t10); u32 _n = _o + 8; pp_st_u32(_t10, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((14 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u16(_fp + 0));
                }
                ;
            }
        {
            u32 _g = ({ u32 _t11 = 0x801497C8u; u32 _o = pp_ld_u32(_t11); u32 _n = _o + 8; pp_st_u32(_t11, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((218 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(64u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(0, 8) & ((1 << 8) - 1)) << 8) | ((((4 | 2 | 0) ^ 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, LD(gfx_frame.block) + 128 /*.proj*/ + (u32)view * 64u);
        }
        ;
        if (LD(mirror_a))
            {
                mat3_copy(0x80150B70u + (u32)view * 152u, _fp + 4);
                mat3_rotate_z(3.1415927f, _fp + 4);
                if (LD(mirror_b))
                    {
                        pp_st_f32(_fp + 4 + 2 * 12u + 0 * 4u, pp_ld_f32(_fp + 4 + 2 * 12u + 0 * 4u) * -1.0f);
                        pp_st_f32(_fp + 4 + 1 * 12u + 0 * 4u, pp_ld_f32(_fp + 4 + 1 * 12u + 0 * 4u) * -1.0f);
                    }
                guLookAtF(0x801613F0u, 0.0f, 0.0f, 0.0f, -pp_ld_f32(_fp + 4 + 2 * 12u + 0 * 4u), pp_ld_f32(_fp + 4 + 2 * 12u + 1 * 4u), pp_ld_f32(_fp + 4 + 2 * 12u + 2 * 4u), -pp_ld_f32(_fp + 4 + 1 * 12u + 0 * 4u), pp_ld_f32(_fp + 4 + 1 * 12u + 1 * 4u), pp_ld_f32(_fp + 4 + 1 * 12u + 2 * 4u));
            }
        else
            if (LD(mirror_b))
                {
                    guLookAtF(0x801613F0u, 0.0f, 0.0f, 0.0f, - -pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 0 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 1 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 2 * 4u), - -pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 0 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 1 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 2 * 4u));
                }
            else
                {
                    guLookAtF(0x801613F0u, 0.0f, 0.0f, 0.0f, -pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 0 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 1 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 2 * 4u), -pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 0 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 1 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 2 * 4u));
                }
        guLookAtF(0x80124EF0u, pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 0 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 1 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 2 * 12u + 2 * 4u), 0.0f, 0.0f, 0.0f, pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 0 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 1 * 4u), pp_ld_f32(0x80150B70u + (u32)view * 152u + 0 /*.rot*/ + 1 * 12u + 2 * 4u));
        if (LD(g_scene.view_scale) != (f32)1)
            {
                s32 j;
                for (i = 0; i < 3; i++)
                    {
                        for (j = 0; j < 3; j++)
                            pp_st_f32(0x80124EF0u + (u32)i * 16u + (u32)j * 4u, pp_ld_f32(0x80124EF0u + (u32)i * 16u + (u32)j * 4u) * LD(g_scene.view_scale));
                    }
            }
        billboard_yaw_mtx(0x80124F30u + 0 * 16u);
        i = LD(g_num_humans);
        if ((i < 2) != 0)
            {
                pp_st_s16(LD(gfx_frame.block) + 64 /*.vtx*/ + (u32)view * 16u + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(0x80124EF0u + 0 * 16u + 2 * 4u) * 4.8e2f));
                pp_st_s16(LD(gfx_frame.block) + 64 /*.vtx*/ + (u32)view * 16u + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(0x80124EF0u + 1 * 16u + 2 * 4u) * 4.8e2f));
                pp_st_s16(LD(gfx_frame.block) + 64 /*.vtx*/ + (u32)view * 16u + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(0x80124EF0u + 2 * 16u + 2 * 4u) * 4.8e2f));
            }
        else
            {
                pp_st_s16(LD(gfx_frame.block) + 64 /*.vtx*/ + (u32)view * 16u + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, 0);
                pp_st_s16(LD(gfx_frame.block) + 64 /*.vtx*/ + (u32)view * 16u + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, 0);
                pp_st_s16(LD(gfx_frame.block) + 64 /*.vtx*/ + (u32)view * 16u + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, 0);
            }
        mtx_rot_to_fixed(0x801613F0u, pp_ld_u32(0x8015B250u) + 384 /*.look*/ + (u32)view * 64u);
        {
            u32 _g = ({ u32 _t15 = 0x801497C8u; u32 _o = pp_ld_u32(_t15); u32 _n = _o + 8; pp_st_u32(_t15, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((218 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(64u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(0, 8) & ((1 << 8) - 1)) << 8) | ((((4 | 0 | 0) ^ 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, LD(gfx_frame.block) + 384 /*.look*/ + (u32)view * 64u);
        }
        ;
        guMtxIdent(pp_ld_u32(0x8015B250u) + 1664 /*.ident*/);
        if (!LD(mirror_b))
            {
                pp_st_s32(LD(gfx_frame.block) + 1664 /*.ident*/ + 0 /*.m*/ + 0 * 16u + 0 * 4u, (s32)4294901760u);
            }
        {
            u32 _g = ({ u32 _t16 = 0x801497C8u; u32 _o = pp_ld_u32(_t16); u32 _n = _o + 8; pp_st_u32(_t16, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((218 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(64u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(0, 8) & ((1 << 8) - 1)) << 8) | ((((0 | 2 | 0) ^ 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, LD(gfx_frame.block) + 1664 /*.ident*/);
        }
        ;
        pp_st_u32(0x80161430u, 0);
        ST(scene_extra.root_a_filter, 0);
        ST(scene_extra.root_a, -1);
        ST(scene_extra.root_b_filter, 0);
        ST(scene_extra.root_b, -1);
        if (LD(g_scene.root) >= 0)
            {
                scene_walk(0x801497C8u, 0, 0x8012E700u + (u32)pp_ld_s16(0x8015B254u) * 68u, view, 0, 1, 0, 0);
                ST(arr_8017A510, 4, ortho, -1);
                ST(gfx_state.last_texture, 0);
            }
        fog = 1;
        poly = 0x8015B268u;
        mode = -1;
        for (i = 0; i < LD(prim_pool.count); i++, ({ u32 _o = poly; poly += 88u; _o; }))
            {
                s32 j;
                if (pp_ld_u16(poly + 2 /*.flags*/) & 32768)
                    {
                        continue;
                    }
                if (!(pp_ld_u16(poly + 2 /*.flags*/) & (1 << view)))
                    {
                        continue;
                    }
                if (pp_ld_s16(poly + 0 /*.count*/) == 0)
                    {
                        continue;
                    }
                {
                    u32 _g = ({ u32 _t17 = 0x801497C8u; u32 _o = pp_ld_u32(_t17); u32 _n = _o + 8; pp_st_u32(_t17, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                }
                ;
                if (pp_ld_u16(poly + 2 /*.flags*/) & 8192)
                    {
                        if (depth < 0)
                            {
                                {
                                    u32 _g = ({ u32 _t18 = 0x801497C8u; u32 _o = pp_ld_u32(_t18); u32 _n = _o + 8; pp_st_u32(_t18, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 << 2);
                                }
                                ;
                                if (depth != pp_ld_s16(poly + 6 /*.z*/))
                                    {
                                        {
                                            u32 _g = ({ u32 _t19 = 0x801497C8u; u32 _o = pp_ld_u32(_t19); u32 _n = _o + 8; pp_st_u32(_t19, _n); _o; });
                                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (238 & (u32)((1 << 8) - 1)) << 24);
                                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, (((u32)pp_ld_s16(poly + 6 /*.z*/) & ((1 << 16) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                        }
                                        ;
                                    }
                                depth = pp_ld_s16(poly + 6 /*.z*/);
                            }
                    }
                else
                    if (depth >= 0)
                        {
                            depth = -1;
                            {
                                u32 _g = ({ u32 _t20 = 0x801497C8u; u32 _o = pp_ld_u32(_t20); u32 _n = _o + 8; pp_st_u32(_t20, _n); _o; });
                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 2);
                            }
                            ;
                        }
                if (pp_ld_u16(poly + 2 /*.flags*/) & 16384)
                    {
                        if (mode != 0)
                            {
                                mode = 0;
                                {
                                    u32 _g = ({ u32 _t21 = 0x801497C8u; u32 _o = pp_ld_u32(_t21); u32 _n = _o + 8; pp_st_u32(_t21, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 5259840 | 0);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t22 = 0x801497C8u; u32 _o = pp_ld_u32(_t22); u32 _n = _o + 8; pp_st_u32(_t22, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((16777215 & (u32)((1 << 24) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4294833915u);
                                }
                                ;
                            }
                        {
                            u32 _g = ({ u32 _t23 = 0x801497C8u; u32 _o = pp_ld_u32(_t23); u32 _n = _o + 8; pp_st_u32(_t23, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((250 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 8) - 1)) << 8) | ((0 & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 0 * 1u) & (u32)((1 << 8) - 1)) << 24) | ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 1 * 1u) & (u32)((1 << 8) - 1)) << 16) | ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 2 * 1u) & (u32)((1 << 8) - 1)) << 8) | ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 3 * 1u) & (u32)((1 << 8) - 1)) << 0));
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t24 = 0x801497C8u; u32 _o = pp_ld_u32(_t24); u32 _n = _o + 8; pp_st_u32(_t24, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((246 & (u32)((1 << 8) - 1)) << 24) | (((u32)pp_f2i_s16(pp_ld_f32(poly + 8 /*.u*/ + 0 /*.rect*/ + 24 /*.y1*/)) & ((1 << 10) - 1)) << 2) | (((u32)pp_f2i_s16(pp_ld_f32(poly + 8 /*.u*/ + 0 /*.rect*/ + 20 /*.x1*/)) & ((1 << 10) - 1)) << 14));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, (((u32)pp_f2i_s16(pp_ld_f32(poly + 8 /*.u*/ + 0 /*.rect*/ + 4 /*.y0*/)) & ((1 << 10) - 1)) << 2) | (((u32)pp_f2i_s16(pp_ld_f32(poly + 8 /*.u*/ + 0 /*.rect*/ + 0 /*.x0*/)) & ((1 << 10) - 1)) << 14));
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t25 = 0x801497C8u; u32 _o = pp_ld_u32(_t25); u32 _n = _o + 8; pp_st_u32(_t25, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                        }
                        ;
                        continue;
                    }
                for (j = 0; j < pp_ld_s16(poly + 0 /*.count*/); j++)
                    {
                        if (!(pp_ld_u16(poly + 2 /*.flags*/) & 16))
                            {
                                pp_st_f32(_fp + 40 + 0 * 4u, pp_ld_f32(poly + 8 /*.u*/ + 0 /*.v*/ + (u32)j * 20u + 0 /*.pos*/ + 0 * 4u) - pp_ld_f32(0x80150B70u + (u32)view * 152u + 36 /*.pos*/ + 0 * 4u) * 16.0f);
                                pp_st_f32(_fp + 40 + 1 * 4u, pp_ld_f32(poly + 8 /*.u*/ + 0 /*.v*/ + (u32)j * 20u + 0 /*.pos*/ + 1 * 4u) - LD(views, view, pos[1]) * 16.0f);
                                pp_st_f32(_fp + 40 + 2 * 4u, pp_ld_f32(poly + 8 /*.u*/ + 0 /*.v*/ + (u32)j * 20u + 0 /*.pos*/ + 2 * 4u) - LD(views, view, pos[2]) * 16.0f);
                                if (pp_ld_f32(_fp + 40 + 0 * 4u) <= -32768.0f || 32768.0f <= pp_ld_f32(_fp + 40 + 0 * 4u) || pp_ld_f32(_fp + 40 + 1 * 4u) <= -32768.0f || 32768.0f <= pp_ld_f32(_fp + 40 + 1 * 4u) || pp_ld_f32(_fp + 40 + 2 * 4u) <= -32768.0f || 32768.0f <= pp_ld_f32(_fp + 40 + 2 * 4u))
                                    {
                                        goto skip;
                                    }
                            }
                        else
                            {
                                vec3_mul_mat3(poly + 8 /*.u*/ + 0 /*.v*/ + (u32)j * 20u + 0 /*.pos*/, _fp + 40, 0x80150B70u + (u32)view * 152u);
                            }
                        pp_st_s16(pp_ld_u32(0x80161434u) + (u32)j * 16u + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 40 + 0 * 4u)));
                        pp_st_s16(pp_ld_u32(0x80161434u) + (u32)j * 16u + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 40 + 1 * 4u)));
                        pp_st_s16(pp_ld_u32(0x80161434u) + (u32)j * 16u + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 40 + 2 * 4u)));
                        rom_memcpy((u32)j * 16u + pp_ld_u32(0x80161434u) + 0 /*.v*/ + 8 /*.tc*/, poly + 8 /*.u*/ + 0 /*.v*/ + (u32)j * 20u + 12 /*.tc*/, 8);
                    }
                if ((pp_ld_u16(poly + 2 /*.flags*/) & 256) && fog)
                    {
                        fog = 0;
                        mode = -1;
                        {
                            u32 _g = ({ u32 _t26 = 0x801497C8u; u32 _o = pp_ld_u32(_t26); u32 _n = _o + 8; pp_st_u32(_t26, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)65536 & ((1 << 24) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t27 = 0x801497C8u; u32 _o = pp_ld_u32(_t27); u32 _n = _o + 8; pp_st_u32(_t27, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t28 = 0x801497C8u; u32 _o = pp_ld_u32(_t28); u32 _n = _o + 8; pp_st_u32(_t28, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 20);
                        }
                        ;
                    }
                else
                    if (!(pp_ld_u16(poly + 2 /*.flags*/) & 256) && !fog)
                        {
                            fog = 1;
                            mode = -1;
                            {
                                u32 _g = ({ u32 _t29 = 0x801497C8u; u32 _o = pp_ld_u32(_t29); u32 _n = _o + 8; pp_st_u32(_t29, _n); _o; });
                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)0 & ((1 << 24) - 1)) << 0));
                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 65536);
                            }
                            ;
                            {
                                u32 _g = ({ u32 _t30 = 0x801497C8u; u32 _o = pp_ld_u32(_t30); u32 _n = _o + 8; pp_st_u32(_t30, _n); _o; });
                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                            }
                            ;
                            {
                                u32 _g = ({ u32 _t31 = 0x801497C8u; u32 _o = pp_ld_u32(_t31); u32 _n = _o + 8; pp_st_u32(_t31, _n); _o; });
                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 << 20);
                            }
                            ;
                        }
                if (fog)
                    {
                        {
                            u32 _g = ({ u32 _t32 = 0x801497C8u; u32 _o = pp_ld_u32(_t32); u32 _n = _o + 8; pp_st_u32(_t32, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((250 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 8) - 1)) << 8) | ((0 & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 0 * 1u) & (u32)((1 << 8) - 1)) << 24) | ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 1 * 1u) & (u32)((1 << 8) - 1)) << 16) | ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 2 * 1u) & (u32)((1 << 8) - 1)) << 8) | ((pp_ld_u8(poly + 8 /*.u*/ + 0 /*.rect*/ + 16 /*.col*/ + 3 * 1u) & (u32)((1 << 8) - 1)) << 0));
                        }
                        ;
                    }
                if (pp_ld_u16(poly + 2 /*.flags*/) & 1024)
                    {
                        u32 tex;
                        tex = LD(arr_80151AE8, pp_ld_u16(poly + 4 /*.tex*/) >> 10, first) + (u32)(pp_ld_u16(poly + 4 /*.tex*/) & 1023) * 36u;
                        if (tex != LD(gfx_state.last_texture))
                            {
                                render_display_list(0x801497C8u, pp_ld_u32(0x80151AE8u + (u32)(pp_ld_u16(poly + 4 /*.tex*/) >> 10) * 8u + 0 /*.tex*/) + (u32)(pp_ld_u16(poly + 4 /*.tex*/) & 1023) * 36u, 0, 0, pp_ld_u32(0x80138670u + (u32)(pp_ld_u16(poly + 4 /*.tex*/) >> 10) * 8u + 0 /*.pal*/));
                                ST(gfx_state.last_texture, tex);
                            }
                        if (pp_ld_u16(poly + 2 /*.flags*/) & 512)
                            {
                                if (mode != 2)
                                    {
                                        mode = 2;
                                        if (!fog)
                                            {
                                                {
                                                    u32 _g = ({ u32 _t33 = 0x801497C8u; u32 _o = pp_ld_u32(_t33); u32 _n = _o + 8; pp_st_u32(_t33, _n); _o; });
                                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 5261936 | 0);
                                                }
                                                ;
                                                {
                                                    u32 _g = ({ u32 _t34 = 0x801497C8u; u32 _o = pp_ld_u32(_t34); u32 _n = _o + 8; pp_st_u32(_t34, _n); _o; });
                                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((1185828 & (u32)((1 << 24) - 1)) << 0));
                                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4281597951u);
                                                }
                                                ;
                                            }
                                        else
                                            {
                                                {
                                                    u32 _g = ({ u32 _t35 = 0x801497C8u; u32 _o = pp_ld_u32(_t35); u32 _n = _o + 8; pp_st_u32(_t35, _n); _o; });
                                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 3356510800u | 0);
                                                }
                                                ;
                                                {
                                                    u32 _g = ({ u32 _t36 = 0x801497C8u; u32 _o = pp_ld_u32(_t36); u32 _n = _o + 8; pp_st_u32(_t36, _n); _o; });
                                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((1185791 & (u32)((1 << 24) - 1)) << 0));
                                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4294966840u);
                                                }
                                                ;
                                            }
                                    }
                            }
                        else
                            if (mode != 3)
                                {
                                    mode = 3;
                                    if (!fog)
                                        {
                                            {
                                                u32 _g = ({ u32 _t37 = 0x801497C8u; u32 _o = pp_ld_u32(_t37); u32 _n = _o + 8; pp_st_u32(_t37, _n); _o; });
                                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 5259840 | 0);
                                            }
                                            ;
                                            {
                                                u32 _g = ({ u32 _t38 = 0x801497C8u; u32 _o = pp_ld_u32(_t38); u32 _n = _o + 8; pp_st_u32(_t38, _n); _o; });
                                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((1185828 & (u32)((1 << 24) - 1)) << 0));
                                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4281597951u);
                                            }
                                            ;
                                        }
                                    else
                                        {
                                            {
                                                u32 _g = ({ u32 _t39 = 0x801497C8u; u32 _o = pp_ld_u32(_t39); u32 _n = _o + 8; pp_st_u32(_t39, _n); _o; });
                                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 3356508736u | 0);
                                            }
                                            ;
                                            {
                                                u32 _g = ({ u32 _t40 = 0x801497C8u; u32 _o = pp_ld_u32(_t40); u32 _n = _o + 8; pp_st_u32(_t40, _n); _o; });
                                                pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((1185791 & (u32)((1 << 24) - 1)) << 0));
                                                pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4294966840u);
                                            }
                                            ;
                                        }
                                }
                    }
                else
                    if (mode != 1)
                        {
                            mode = 1;
                            if (!fog)
                                {
                                    {
                                        u32 _g = ({ u32 _t41 = 0x801497C8u; u32 _o = pp_ld_u32(_t41); u32 _n = _o + 8; pp_st_u32(_t41, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 5261904 | 0);
                                    }
                                    ;
                                    {
                                        u32 _g = ({ u32 _t42 = 0x801497C8u; u32 _o = pp_ld_u32(_t42); u32 _n = _o + 8; pp_st_u32(_t42, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((16777215 & (u32)((1 << 24) - 1)) << 0));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4294867260u);
                                    }
                                    ;
                                }
                            else
                                {
                                    {
                                        u32 _g = ({ u32 _t43 = 0x801497C8u; u32 _o = pp_ld_u32(_t43); u32 _n = _o + 8; pp_st_u32(_t43, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 3 - 29) & (u32)((1 << 8) - 1)) << 8) | (((29 - 1) & (u32)((1 << 8) - 1)) << 0));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 3356510832u | 0);
                                    }
                                    ;
                                    {
                                        u32 _g = ({ u32 _t44 = 0x801497C8u; u32 _o = pp_ld_u32(_t44); u32 _n = _o + 8; pp_st_u32(_t44, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((16777215 & (u32)((1 << 24) - 1)) << 0));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4294866488u);
                                    }
                                    ;
                                }
                        }
                {
                    u32 _g = ({ u32 _t45 = 0x801497C8u; u32 _o = pp_ld_u32(_t45); u32 _n = _o + 8; pp_st_u32(_t45, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((1 & (u32)((1 << 8) - 1)) << 24) | (((u32)pp_ld_s16(poly + 0 /*.count*/) & ((1 << 8) - 1)) << 12) | (((u32)(0 + pp_ld_s16(poly + 0 /*.count*/)) & ((1 << 7) - 1)) << 1));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x80161434u));
                }
                ;
                pp_st_u32(0x80161434u, pp_ld_u32(0x80161434u) + (u32)(s32)pp_ld_s16(poly + 0 /*.count*/) * 16u);
                if (pp_ld_u16(poly + 2 /*.flags*/) & 4096)
                    {
                        {
                            u32 _g = ({ u32 _t47 = 0x801497C8u; u32 _o = pp_ld_u32(_t47); u32 _n = _o + 8; pp_st_u32(_t47, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((6 & (u32)((1 << 8) - 1)) << 24) | (0 == 0 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((1 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((1 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0) : (((1 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0))));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 == 0 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((1 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((1 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (((1 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0)));
                        }
                        ;
                        if (pp_ld_s16(poly + 0 /*.count*/) >= 4)
                            {
                                {
                                    u32 _g = ({ u32 _t48 = 0x801497C8u; u32 _o = pp_ld_u32(_t48); u32 _n = _o + 8; pp_st_u32(_t48, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((6 & (u32)((1 << 8) - 1)) << 24) | (0 == 0 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((3 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((3 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (((3 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0))));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 == 0 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((3 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((3 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0) : (((3 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0)));
                                }
                                ;
                            }
                    }
                else
                    if (LD(mirror_b))
                        {
                            if (pp_ld_s16(poly + 0 /*.count*/) == 3)
                                {
                                    {
                                        u32 _g = ({ u32 _t49 = 0x801497C8u; u32 _o = pp_ld_u32(_t49); u32 _n = _o + 8; pp_st_u32(_t49, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((5 & (u32)((1 << 8) - 1)) << 24) | (0 == 0 ? (((1 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((1 * 2) & (u32)((1 << 8) - 1)) << 0) : (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((1 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0))));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                                    }
                                    ;
                                }
                            else
                                {
                                    {
                                        u32 _g = ({ u32 _t50 = 0x801497C8u; u32 _o = pp_ld_u32(_t50); u32 _n = _o + 8; pp_st_u32(_t50, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((6 & (u32)((1 << 8) - 1)) << 24) | (0 == 0 ? (((1 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((1 * 2) & (u32)((1 << 8) - 1)) << 0) : (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((1 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0))));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 == 0 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((3 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((3 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0) : (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((3 * 2) & (u32)((1 << 8) - 1)) << 0)));
                                    }
                                    ;
                                }
                        }
                    else
                        {
                            if (pp_ld_s16(poly + 0 /*.count*/) == 3)
                                {
                                    {
                                        u32 _g = ({ u32 _t51 = 0x801497C8u; u32 _o = pp_ld_u32(_t51); u32 _n = _o + 8; pp_st_u32(_t51, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((5 & (u32)((1 << 8) - 1)) << 24) | (0 == 0 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((1 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((1 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (((1 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0))));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                                    }
                                    ;
                                }
                            else
                                {
                                    {
                                        u32 _g = ({ u32 _t52 = 0x801497C8u; u32 _o = pp_ld_u32(_t52); u32 _n = _o + 8; pp_st_u32(_t52, _n); _o; });
                                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((6 & (u32)((1 << 8) - 1)) << 24) | (0 == 0 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((1 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((1 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0) : (((1 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0))));
                                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 == 0 ? (((0 * 2) & (u32)((1 << 8) - 1)) << 16) | (((2 * 2) & (u32)((1 << 8) - 1)) << 8) | (((3 * 2) & (u32)((1 << 8) - 1)) << 0) : (0 == 1 ? (((2 * 2) & (u32)((1 << 8) - 1)) << 16) | (((3 * 2) & (u32)((1 << 8) - 1)) << 8) | (((0 * 2) & (u32)((1 << 8) - 1)) << 0) : (((3 * 2) & (u32)((1 << 8) - 1)) << 16) | (((0 * 2) & (u32)((1 << 8) - 1)) << 8) | (((2 * 2) & (u32)((1 << 8) - 1)) << 0)));
                                    }
                                    ;
                                }
                        }
skip:
                ;
            }
        if (LD(arr_8017A510, 4, ortho) != 1)
            {
                {
                    u32 _g = ({ u32 _t53 = 0x801497C8u; u32 _o = pp_ld_u32(_t53); u32 _n = _o + 8; pp_st_u32(_t53, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 14 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 2 << 14);
                }
                ;
                ST(arr_8017A510, 4, ortho, 1);
            }
        if (depth >= 0)
            {
                {
                    u32 _g = ({ u32 _t54 = 0x801497C8u; u32 _o = pp_ld_u32(_t54); u32 _n = _o + 8; pp_st_u32(_t54, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 2);
                }
                ;
            }
        if (!fog)
            {
                {
                    u32 _g = ({ u32 _t55 = 0x801497C8u; u32 _o = pp_ld_u32(_t55); u32 _n = _o + 8; pp_st_u32(_t55, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)0 & ((1 << 24) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 65536);
                }
                ;
                {
                    u32 _g = ({ u32 _t56 = 0x801497C8u; u32 _o = pp_ld_u32(_t56); u32 _n = _o + 8; pp_st_u32(_t56, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                }
                ;
                {
                    u32 _g = ({ u32 _t57 = 0x801497C8u; u32 _o = pp_ld_u32(_t57); u32 _n = _o + 8; pp_st_u32(_t57, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 << 20);
                }
                ;
            }
        if (LD(scene_extra.root_a) >= 0)
            {
                u32 n = 0x8012E700u + (u32)LD(scene_extra.root_a) * 68u;
                ST(scene_extra.root_a_filter, 1);
                ST(scene_extra.root_b_filter, 0);
                scene_walk(0x801497C8u, 0, n, view, 0, 1, 0, 0);
                ST(arr_8017A510, 4, ortho, -1);
                ST(gfx_state.last_texture, 0);
            }
        if (LD(scene_extra.root_b) >= 0)
            {
                u32 n = 0x8012E700u + (u32)LD(scene_extra.root_b) * 68u;
                ST(scene_extra.root_a_filter, 0);
                ST(scene_extra.root_b_filter, 1);
                scene_walk(0x801497C8u, 0, n, view, 0, 1, 0, 0);
                ST(arr_8017A510, 4, ortho, -1);
                ST(gfx_state.last_texture, 0);
            }
    }
}

PPRet pp_thunk_render_view(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_view((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_render_view = { "render_view", 0x8009F058u, "ii", 'v', 32, pp_thunk_render_view, 'g' };
