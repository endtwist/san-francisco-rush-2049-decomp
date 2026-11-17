/*
 * car_paint_palette_build — builds the 256-colour palette of a car part (the name does
 * not match).
 *
 * Despite the name nothing is unloaded. For car slot `index` it sets the byte
 * 0x8013FE90[index], fetches the 256-colour palette named with `palette + 1`
 * (format string 0x80123498) and copies it into a temporary buffer. If `first`
 * is 0 colours 1..31 are replaced by grey ramps from the red channel brightened
 * by 25%; likewise colours 33..63 when `second` is 0. Colours 32, 64 and 96 are
 * set to the entries `first`, `second` and `third` of the colour table at
 * 0x8013F300, and the 31, 31 and 30 colours after them to ramps from that colour
 * toward black (rgba5551_lerp, steps of 8 out of 255). The result is copied over
 * the slot's palette data (descriptor 0x8013FEE0 + index * 24, data at +20) and
 * the descriptor is stored in the palette word of the slot's two scene nodes.
 * The buffer is freed under the lock 0x80152770.
 *
 * ROM: 0x800B10D4 (1248 bytes)
 */
#include "pp_rt.h"

static u32 pp_rgba5551_lerp(s32 ratio, u32 left, u32 right);
static void pp_scene_node_sound_set(s32 id, u32 descriptor);
void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third);

/* Blends two RGBA5551 colours by ratio / 255 per channel; the result has the alpha bit set. Ratio 0 returns left and 255 or more returns right (ROM 0x800B0EA0). */
static
u32 pp_rgba5551_lerp(s32 ratio, u32 left, u32 right)
{
    {
        u32 inverse;
        u32 red;
        u32 green;
        u32 blue;
        if (ratio == 0)
            return left;
        if (ratio >= 255)
            return right;
        inverse = 255u - (u32)ratio;
        red = (u32)(((s32)((left & 63488) * inverse + (right & 63488) * (u32)ratio) >> 8) & 63488);
        green = (u32)(((s32)((left & 1984) * inverse + (right & 1984) * (u32)ratio) >> 8) & 1984);
        blue = (u32)(((s32)((left & 62) * inverse + (right & 62) * (u32)ratio) >> 8) & 62);
        return red | green | blue | 1;
    }
}

/* Stores a palette descriptor in the palette word of scene node `id` (ROM 0x800B0F60). */
static
void pp_scene_node_sound_set(s32 id, u32 descriptor)
{
    {
        pp_st_u32(0x8012E700u + (u32)id * 68u + 56 /*Model68.palette*/, descriptor);
    }
}

void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third)
{
    PP_FRAME(_fp, 80);
    {
        u32 colors;
        u32 cursor;
        s32 i;
        s32 ratio;
        s32 value;
        u32 first_color;
        u32 second_color;
        u32 third_color;
        u32 descriptor;
        pp_st_u8(0x8013FE90u + (u32)index * 1u, 1);
        colors = pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai(512));
        (s32)pp_call_i(0x80004990u, "iii", "sprintf", 3, pp_ai(_fp + 0), pp_ai(0x80123498u), pp_ai((u32)(palette + 1)));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(colors), pp_ai(pp_ld_u32(pp_call_i(0x800B0F68u, "iiiii", "res_palette_find", 5, pp_ai(_fp + 0), pp_ai(_fp + 32), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)) + 20 /*Resource24.data*/)), pp_ai(512));
        if (first == 0)
            {
                for (i = 1; i < 32; i++)
                    {
                        u32 p = colors + (u32)i * 2u;
                        value = pp_f2i_s32((f32)(((pp_ld_u16(colors + (u32)i * 2u) >> 11) & 127) << 3) * 1.25f);
                        if (value > 255)
                            value = 255;
                        pp_st_u16(colors + (u32)i * 2u, (u16)(((value << 8) & 63488) | ((value << 3) & 1984) | ((value >> 2) & 62) | 1));
                    }
            }
        else
            if (second == 0)
                {
                    for (i = 33; i < 64; i++)
                        {
                            u32 p = colors + (u32)i * 2u;
                            value = pp_f2i_s32((f32)(((pp_ld_u16(colors + (u32)i * 2u) >> 11) & 127) << 3) * 1.25f);
                            if (value > 255)
                                value = 255;
                            pp_st_u16(colors + (u32)i * 2u, (u16)(((value << 8) & 63488) | ((value << 3) & 1984) | ((value >> 2) & 62) | 1));
                        }
                }
        first_color = pp_ld_u32(0x8013F300u + first * 4u);
        second_color = pp_ld_u32(0x8013F300u + second * 4u);
        third_color = pp_ld_u32(0x8013F300u + third * 4u);
        pp_st_u16(colors + 32 * 2u, (u16)first_color);
        for (ratio = 0, cursor = colors + 33 * 2u; ratio < 248; ratio = ratio + 8)
            pp_st_u16(({ u32 _o = cursor; cursor += 2u; _o; }), (u16)pp_rgba5551_lerp(ratio, first_color, 1));
        pp_st_u16(colors + 64 * 2u, (u16)second_color);
        for (ratio = 0, cursor = colors + 65 * 2u; ratio < 248; ratio = ratio + 8)
            pp_st_u16(({ u32 _o = cursor; cursor += 2u; _o; }), (u16)pp_rgba5551_lerp(ratio, second_color, 1));
        pp_st_u16(colors + 96 * 2u, (u16)third_color);
        for (ratio = 0, cursor = colors + 97 * 2u; ratio < 240; ratio = ratio + 8)
            pp_st_u16(({ u32 _o = cursor; cursor += 2u; _o; }), (u16)pp_rgba5551_lerp(ratio, third_color, 1));
        descriptor = 0x8013FEE0u + (u32)index * 24u;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(descriptor + 20 /*Resource24.data*/)), pp_ai(colors), pp_ai(512));
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(colors), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        pp_scene_node_sound_set(pp_ld_s16(0x80139320u + (u32)index * 64u + 0 /*Handles64.root*/ + 0 /*Handle.halves*/ + 2 /*.id*/), descriptor);
        pp_scene_node_sound_set(pp_ld_s16(0x80139320u + (u32)index * 64u + 16 /*Handles64.secondary*/ + 0 /*Handle.halves*/ + 2 /*.id*/), descriptor);
    }
}

PPRet pp_thunk_car_paint_palette_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_paint_palette_build((s16)a[0].v.i, (s16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_car_paint_palette_build = { "car_paint_palette_build", 0x800B10D4u, "iiiii", 'v', 32, pp_thunk_car_paint_palette_build, 'g' };
