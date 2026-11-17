/*
 * init_road — places a car at its start position and resets its per-wheel road state.
 *
 * Takes the car. Copies the start orientation (car+1760) to the live orientation
 * (car+748), to the second copy at car+1952 and to the car's race record
 * (0x80152818 + slot*952 + 44); when the byte at 0x801427A1 is set it also
 * re-normalises the orientation. The world position (car+556) is the start
 * position (car+1748) plus the start offset (car+1796) rotated by the orientation;
 * it is copied to car+1940, car+1868 and the record's +8. For each of the four
 * wheels it then builds the world positions of the tire and body corners (rotated
 * corner offset plus the car position, with the body corner copied to its
 * "last" slot), zeroes suspension compression, tire compression, road boost and
 * sound flags, and sets the road code to 8 (airborne).
 *
 * ROM: 0x800CF374 (656 bytes)
 */
#include "pp_rt.h"

void pp_init_road(u32 m);

void pp_init_road(u32 m)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(m + 1760 /*.inituvs*/), pp_ai(m + 748 /*.uvs*/));
        if (pp_ld_s8(0x801427A1u))
            {
                pp_call_v(0x800CF290u, "i", "menu_video_settings", 1, pp_ai(m));
            }
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(m + 1760 /*.inituvs*/), pp_ai(m + 1952 /*.uvs2*/));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(m + 1760 /*.inituvs*/), pp_ai(0x80152818u + (u32)pp_ld_s16(m + 1990 /*.slot*/) * 952u + 44 /*.uvs*/));
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(m + 1796 /*.initoffset*/), pp_ai(_fp + 0), pp_ai(m + 748 /*.uvs*/));
        {
            pp_st_f32(m + 556 /*.RWR*/ + 0 * 4u, pp_ld_f32(m + 1748 /*.initpos*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u));
            pp_st_f32(m + 556 /*.RWR*/ + 1 * 4u, pp_ld_f32(m + 1748 /*.initpos*/ + 1 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u));
            pp_st_f32(m + 556 /*.RWR*/ + 2 * 4u, pp_ld_f32(m + 1748 /*.initpos*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u));
        }
        ;
        {
            pp_st_f32(m + 1940 /*.EPRWR*/ + 0 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 0 * 4u));
            pp_st_f32(m + 1940 /*.EPRWR*/ + 1 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 1 * 4u));
            pp_st_f32(m + 1940 /*.EPRWR*/ + 2 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 2 * 4u));
        }
        ;
        {
            pp_st_f32(m + 1868 /*.base_RWR*/ + 0 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 0 * 4u));
            pp_st_f32(m + 1868 /*.base_RWR*/ + 1 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 1 * 4u));
            pp_st_f32(m + 1868 /*.base_RWR*/ + 2 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 2 * 4u));
        }
        ;
        {
            pp_st_f32(0x80152818u + (u32)pp_ld_s16(m + 1990 /*.slot*/) * 952u + 8 /*.RWR*/ + 0 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 0 * 4u));
            pp_st_f32(0x80152818u + (u32)pp_ld_s16(m + 1990 /*.slot*/) * 952u + 8 /*.RWR*/ + 1 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 1 * 4u));
            pp_st_f32(0x80152818u + (u32)pp_ld_s16(m + 1990 /*.slot*/) * 952u + 8 /*.RWR*/ + 2 * 4u, pp_ld_f32(m + 556 /*.RWR*/ + 2 * 4u));
        }
        ;
        for (i = 0; i < 4; i++)
            {
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(pp_ld_u32(m + 0 /*.car*/) + 112 /*.TIRER*/ + (u32)i * 12u), pp_ai(m + 580 /*.TIRERWR*/ + (u32)i * 12u), pp_ai(m + 748 /*.uvs*/));
                {
                    pp_st_f32(m + 580 /*.TIRERWR*/ + (u32)i * 12u + 0 * 4u, pp_ld_f32(m + 580 /*.TIRERWR*/ + (u32)i * 12u + 0 * 4u) + pp_ld_f32(m + 556 /*.RWR*/ + 0 * 4u));
                    pp_st_f32(m + 580 /*.TIRERWR*/ + (u32)i * 12u + 1 * 4u, pp_ld_f32(m + 580 /*.TIRERWR*/ + (u32)i * 12u + 1 * 4u) + pp_ld_f32(m + 556 /*.RWR*/ + 1 * 4u));
                    pp_st_f32(m + 580 /*.TIRERWR*/ + (u32)i * 12u + 2 * 4u, pp_ld_f32(m + 580 /*.TIRERWR*/ + (u32)i * 12u + 2 * 4u) + pp_ld_f32(m + 556 /*.RWR*/ + 2 * 4u));
                }
                ;
                pp_st_f32(m + 1484 /*.suscomp*/ + (u32)i * 4u, (f32)0);
                pp_st_f32(m + 1500 /*.tpcomp*/ + (u32)i * 4u, (f32)0);
                pp_st_u16(m + 1564 /*.roadcode*/ + (u32)i * 2u, 8);
                pp_st_u32(m + 1548 /*.sviscode*/ + (u32)i * 4u, pp_ld_u16(m + 1564 /*.roadcode*/ + (u32)i * 2u));
                pp_st_u16(m + 1572 /*.roadboost*/ + (u32)i * 2u, 0);
                pp_st_u16(m + 1580 /*.sound_flags*/ + (u32)i * 2u, 0);
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(m + 244 /*.BODYR*/ + (u32)i * 12u), pp_ai(m + 628 /*.BODYRWR*/ + (u32)i * 12u), pp_ai(m + 748 /*.uvs*/));
                {
                    pp_st_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 0 * 4u, pp_ld_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 0 * 4u) + pp_ld_f32(m + 556 /*.RWR*/ + 0 * 4u));
                    pp_st_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 1 * 4u, pp_ld_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 1 * 4u) + pp_ld_f32(m + 556 /*.RWR*/ + 1 * 4u));
                    pp_st_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 2 * 4u, pp_ld_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 2 * 4u) + pp_ld_f32(m + 556 /*.RWR*/ + 2 * 4u));
                }
                ;
                {
                    pp_st_f32(m + 676 /*.lastBODYRWR*/ + (u32)i * 12u + 0 * 4u, pp_ld_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 0 * 4u));
                    pp_st_f32(m + 676 /*.lastBODYRWR*/ + (u32)i * 12u + 1 * 4u, pp_ld_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 1 * 4u));
                    pp_st_f32(m + 676 /*.lastBODYRWR*/ + (u32)i * 12u + 2 * 4u, pp_ld_f32(m + 628 /*.BODYRWR*/ + (u32)i * 12u + 2 * 4u));
                }
                ;
            }
    }
}

PPRet pp_thunk_init_road(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_road(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_init_road = { "init_road", 0x800CF374u, "i", 'v', 32, pp_thunk_init_road, 'g' };
