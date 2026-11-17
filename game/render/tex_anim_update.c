/*
 * tex_anim_update — per-frame palette and texture animation update.
 *
 * Per-frame update of the track's texture animations. The track number is the
 * s8 at 0x8014978C. It returns at once when bit 8 of 0x801174B4 is set and
 * 0x80156994 is zero.
 * First the palette animations (20-byte records at 0x8011A840[track], ended by a
 * null owner), each with a countdown that is refilled when it runs out. Actions:
 * 0 and 1 rotate the palette entries first..last up or down by one; 2 and 3 swap
 * or rotate blocks of entries; 4, 5 and 6 cycle three fixed palette entries
 * through three colour states with different delays; 7 and 8 light up a row of
 * entries step by step; 9 and 10 move the first/last field and scroll the
 * texture's display list in x or y with tex_dl_scroll.
 * Then the object animations (20-byte records at 0x8011A31C[track], ended by a
 * zero count): when the delay has run out, the frame index steps up or down
 * (wrapping) and the object's image address is set from the frame table, with
 * tex_dl_set_image, or its commands pointer when flag 0x8000000 is set.
 * Records using the frame table 0x8011905C are skipped when 0x80156994 is zero
 * and the track number is 0 to 5.
 *
 * ROM: 0x800BD2C8 (1884 bytes)
 */
#include "pp_rt.h"

void pp_tex_anim_update(void);

void pp_tex_anim_update(void)
{
    {
        u32 palette_animation;
        u32 object_animation;
        u32 palette;
        u16 saved;
        s32 i;
        s32 offset;
        u32 object;
        if ((pp_ld_u32(0x801174B4u) & 8) && !pp_ld_s8(0x80156994u))
            return;
        palette_animation = pp_ld_u32(0x8011A840u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
        if (palette_animation && pp_ld_u32(palette_animation + 0 /*PaletteAnimation20.owner*/))
            {
                do
                    {
                        pp_st_f32(palette_animation + 12 /*PaletteAnimation20.delay*/, pp_ld_f32(palette_animation + 12 /*PaletteAnimation20.delay*/) - pp_ld_f32(0x8002EB94u));
                        if (!(pp_ld_f32(palette_animation + 12 /*PaletteAnimation20.delay*/) > 0.0f))
                            {
                                pp_st_f32(palette_animation + 12 /*PaletteAnimation20.delay*/, pp_ld_f32(palette_animation + 12 /*PaletteAnimation20.delay*/) + (f32)pp_ld_s16(palette_animation + 10 /*PaletteAnimation20.ticks*/) * 0.0333333f);
                                palette = pp_ld_u32(palette_animation + 16 /*PaletteAnimation20.data*/ + 0 /*AnimatedData.palette*/);
                                switch ((s32)pp_ld_u8(palette_animation + 9 /*PaletteAnimation20.action*/))
                                    {
                                        case 0:
                                            i = pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/);
                                        saved = pp_ld_u16(palette + (u32)i * 2u);
                                        for (i--; i >= pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/); i--)
                                            pp_st_u16(palette + (u32)(i + 1) * 2u, pp_ld_u16(palette + (u32)i * 2u));
                                        pp_st_u16(palette + (u32)pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) * 2u, saved);
                                        break;
                                        case 1:
                                            i = pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/);
                                        saved = pp_ld_u16(palette + (u32)i * 2u);
                                        for (i++; i <= pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/); i++)
                                            pp_st_u16(palette + (u32)(i - 1) * 2u, pp_ld_u16(palette + (u32)i * 2u));
                                        pp_st_u16(palette + (u32)pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/) * 2u, saved);
                                        break;
                                        case 2:
                                            offset = pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/) - pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) + 1;
                                        for (i = pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/); i <= pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/); i++)
                                            {
                                                saved = pp_ld_u16(palette + (u32)i * 2u);
                                                pp_st_u16(palette + (u32)i * 2u, pp_ld_u16(palette + (u32)(i + offset) * 2u));
                                                pp_st_u16(palette + (u32)(i + offset) * 2u, saved);
                                            }
                                        break;
                                        case 3:
                                            offset = pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/) - pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) + 1;
                                        for (i = pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/); i <= pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/); i++)
                                            {
                                                saved = pp_ld_u16(palette + (u32)i * 2u);
                                                pp_st_u16(palette + (u32)i * 2u, pp_ld_u16(palette + (u32)(i + offset) * 2u));
                                                pp_st_u16(palette + (u32)(i + offset) * 2u, pp_ld_u16(palette + (u32)(i + offset + offset) * 2u));
                                                pp_st_u16(palette + (u32)(i + offset + offset) * 2u, saved);
                                            }
                                        break;
                                        case 6:
                                            pp_st_u16(palette + (u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + 2) * 2u, 1985);
                                        pp_st_u16(palette + (u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + 1) * 2u, 10561);
                                        pp_st_u16(palette + (u32)pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) * 2u, 10241);
                                        pp_st_u8(palette_animation + 9 /*PaletteAnimation20.action*/, 5);
                                        pp_st_f32(palette_animation + 12 /*PaletteAnimation20.delay*/, 1.0e1f);
                                        break;
                                        case 5:
                                            pp_st_u16(palette + (u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + 2) * 2u, 321);
                                        pp_st_u16(palette + (u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + 1) * 2u, 65473);
                                        pp_st_u16(palette + (u32)pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) * 2u, 10241);
                                        pp_st_u8(palette_animation + 9 /*PaletteAnimation20.action*/, 4);
                                        pp_st_f32(palette_animation + 12 /*PaletteAnimation20.delay*/, 0.5f);
                                        break;
                                        case 4:
                                            pp_st_u16(palette + (u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + 2) * 2u, 321);
                                        pp_st_u16(palette + (u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + 1) * 2u, 10561);
                                        pp_st_u16(palette + (u32)pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) * 2u, 63489);
                                        pp_st_u8(palette_animation + 9 /*PaletteAnimation20.action*/, 6);
                                        pp_st_f32(palette_animation + 12 /*PaletteAnimation20.delay*/, 10.5f);
                                        break;
                                        case 7:
                                            if (pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) < 10)
                                                pp_st_u16(palette + (u32)pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) * 2u, 61441);
                                            else
                                                if (pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) >= 21)
                                                    {
                                                        for (i = 0; i < 10; i++)
                                                            pp_st_u16(palette + (u32)i * 2u, 12421);
                                                        pp_st_s8(palette_animation + 8 /*PaletteAnimation20.step*/, -1);
                                                    }
                                        pp_st_s8(palette_animation + 8 /*PaletteAnimation20.step*/, (s8)(pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) + 1));
                                        break;
                                        case 8:
                                            if (pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) == 0)
                                                pp_st_u16(palette + (u32)(pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) + 7) * 2u, 52851);
                                            else
                                                if (pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) < 8)
                                                    {
                                                        pp_st_u16(palette + (u32)(pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) - 1) * 2u, 61761);
                                                        pp_st_u16(palette + (u32)(pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) + 7) * 2u, 52851);
                                                    }
                                                else
                                                    if (pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) >= 23)
                                                        {
                                                            for (i = 0; i < 7; i++)
                                                                {
                                                                    pp_st_u16(palette + (u32)i * 2u, 12289);
                                                                    pp_st_u16(palette + (u32)(i + 7) * 2u, 4229);
                                                                }
                                                            pp_st_u16(palette + 14 * 2u, 4229);
                                                            pp_st_s8(palette_animation + 8 /*PaletteAnimation20.step*/, -1);
                                                        }
                                        pp_st_s8(palette_animation + 8 /*PaletteAnimation20.step*/, (s8)(pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) + 1));
                                        break;
                                        case 9:
                                            pp_st_s16(palette_animation + 4 /*PaletteAnimation20.first*/, (s16)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) * pp_ld_s32(0x8002EB98u)));
                                        if (pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) < 0)
                                            pp_st_s16(palette_animation + 4 /*PaletteAnimation20.first*/, (s16)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/)));
                                        else
                                            if (pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) >= pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/))
                                                pp_st_s16(palette_animation + 4 /*PaletteAnimation20.first*/, (s16)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) - pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/)));
                                        pp_call_v(0x800BD104u, "iiiii", "tex_dl_scroll", 5, pp_ai(palette), pp_ai((u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) >> 2)), pp_ai((u32)-1), pp_ai((u32)-1), pp_ai((u32)-1));
                                        break;
                                        case 10:
                                            pp_st_s16(palette_animation + 4 /*PaletteAnimation20.first*/, (s16)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + pp_ld_s8(palette_animation + 8 /*PaletteAnimation20.step*/) * pp_ld_s32(0x8002EB98u)));
                                        if (pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) < 0)
                                            pp_st_s16(palette_animation + 4 /*PaletteAnimation20.first*/, (s16)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) + pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/)));
                                        else
                                            if (pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) >= pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/))
                                                pp_st_s16(palette_animation + 4 /*PaletteAnimation20.first*/, (s16)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) - pp_ld_s16(palette_animation + 6 /*PaletteAnimation20.last*/)));
                                        pp_call_v(0x800BD104u, "iiiii", "tex_dl_scroll", 5, pp_ai(palette), pp_ai((u32)-1), pp_ai((u32)(pp_ld_s16(palette_animation + 4 /*PaletteAnimation20.first*/) >> 2)), pp_ai((u32)-1), pp_ai((u32)-1));
                                        break;
                                    }
                            }
                        ({ u32 _o = palette_animation; palette_animation += 20u; _o; });
                    }
                while (pp_ld_u32(palette_animation + 0 /*PaletteAnimation20.owner*/));
            }
        object_animation = pp_ld_u32(0x8011A31Cu + (u32)pp_ld_s8(0x8014978Cu) * 4u);
        if (object_animation && pp_ld_s16(object_animation + 0 /*ObjectAnimation20.count*/))
            {
                do
                    {
                        if (!(!pp_ld_s8(0x80156994u) && pp_ld_s8(0x8014978Cu) >= 0 && pp_ld_s8(0x8014978Cu) < 6 && pp_ld_u32(object_animation + 16 /*ObjectAnimation20.frames*/) == 0x8011905Cu))
                            {
                                pp_st_f32(object_animation + 8 /*ObjectAnimation20.delay*/, pp_ld_f32(object_animation + 8 /*ObjectAnimation20.delay*/) - pp_ld_f32(0x8002EB94u));
                                if (pp_ld_f32(object_animation + 8 /*ObjectAnimation20.delay*/) <= 0.0f)
                                    {
                                        pp_st_f32(object_animation + 8 /*ObjectAnimation20.delay*/, pp_ld_f32(object_animation + 12 /*ObjectAnimation20.interval*/));
                                        if (pp_ld_s16(object_animation + 4 /*ObjectAnimation20.direction*/))
                                            {
                                                pp_st_s16(object_animation + 6 /*ObjectAnimation20.index*/, (s16)(pp_ld_s16(object_animation + 6 /*ObjectAnimation20.index*/) + 1));
                                                if (pp_ld_s16(object_animation + 6 /*ObjectAnimation20.index*/) >= pp_ld_s16(object_animation + 0 /*ObjectAnimation20.count*/))
                                                    pp_st_s16(object_animation + 6 /*ObjectAnimation20.index*/, 0);
                                            }
                                        else
                                            {
                                                pp_st_s16(object_animation + 6 /*ObjectAnimation20.index*/, (s16)(pp_ld_s16(object_animation + 6 /*ObjectAnimation20.index*/) - 1));
                                                if (pp_ld_s16(object_animation + 6 /*ObjectAnimation20.index*/) < 0)
                                                    pp_st_s16(object_animation + 6 /*ObjectAnimation20.index*/, (s16)(pp_ld_s16(object_animation + 0 /*ObjectAnimation20.count*/) - 1));
                                            }
                                        object = pp_ld_u32(pp_ld_u32(object_animation + 16 /*ObjectAnimation20.frames*/) + (u32)pp_ld_s16(object_animation + 2 /*ObjectAnimation20.object_index*/) * 12u + 4 /*AnimationFrame12.object*/);
                                        if (pp_ld_u32(object + 28 /*ObjectView.flags*/) & 134217728)
                                            pp_st_u32(object + 24 /*ObjectView.commands*/, pp_ld_u32(pp_ld_u32(object_animation + 16 /*ObjectAnimation20.frames*/) + (u32)pp_ld_s16(object_animation + 6 /*ObjectAnimation20.index*/) * 12u + 8 /*AnimationFrame12.commands*/));
                                        else
                                            pp_call_v(0x800BD080u, "ii", "tex_dl_set_image", 2, pp_ai(pp_ld_u32(object + 24 /*ObjectView.commands*/)), pp_ai(pp_ld_u32(pp_ld_u32(object_animation + 16 /*ObjectAnimation20.frames*/) + (u32)pp_ld_s16(object_animation + 6 /*ObjectAnimation20.index*/) * 12u + 8 /*AnimationFrame12.commands*/)));
                                    }
                            }
                        ({ u32 _o = object_animation; object_animation += 20u; _o; });
                    }
                while (pp_ld_s16(object_animation + 0 /*ObjectAnimation20.count*/));
            }
    }
}

PPRet pp_thunk_tex_anim_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tex_anim_update();
    return r;
}
const PPPortInfo pp_info_tex_anim_update = { "tex_anim_update", 0x800BD2C8u, "", 'v', 32, pp_thunk_tex_anim_update, 'g' };
