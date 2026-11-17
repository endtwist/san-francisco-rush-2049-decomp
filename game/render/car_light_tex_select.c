/*
 * car_light_tex_select — chooses the eight 16-bit values of a car light object.
 *
 * in+8 is the car index; the light object comes from the table at 0x8013FEF4
 * (24 bytes each). The eight u16 values at object+320 are copied from one of
 * three tables: 0x8011B57C or 0x8011B58C when the light is off (flag 0 or the
 * car's flags lack bit 0x1000 or have bit 0x10), 0x8011B58C or 0x8011B59C when
 * on. The second of each pair is used when the byte at 0x8014978C is 3 or 5.
 *
 * ROM: 0x8008BEA4 (464 bytes)
 */
#include "pp_rt.h"

void pp_car_light_tex_select(u32 in, s16 flag);

/* car_light_tex_select @ 0x8008BEA4 */
void pp_car_light_tex_select(u32 in, s16 flag)
{
    {
        s32 i;
        u32 o;
        s32 ok;
        i = pp_ld_s16(in + 8 /*.idx*/);
        ok = (pp_ld_u32(0x80152900u + (u32)i * 952u + 0 /*.flags*/) & 4096) != 0 && (pp_ld_u32(0x80152900u + (u32)i * 952u + 0 /*.flags*/) & 16) == 0;
        o = pp_ld_u32(0x8013FEF4u + (u32)i * 24u + 0 /*.o*/);
        if (flag == 0 || !ok)
            {
                if (pp_ld_s8(0x8014978Cu) == 3 || pp_ld_s8(0x8014978Cu) == 5)
                    {
                        do
                            {
                                pp_st_u16(o + 320 /*.v*/ + 0 * 2u, pp_ld_u16(0x8011B58Cu + 0 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 1 * 2u, pp_ld_u16(0x8011B58Cu + 1 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 2 * 2u, pp_ld_u16(0x8011B58Cu + 2 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 3 * 2u, pp_ld_u16(0x8011B58Cu + 3 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 4 * 2u, pp_ld_u16(0x8011B58Cu + 4 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 5 * 2u, pp_ld_u16(0x8011B58Cu + 5 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 6 * 2u, pp_ld_u16(0x8011B58Cu + 6 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 7 * 2u, pp_ld_u16(0x8011B58Cu + 7 * 2u));
                            }
                        while (0);
                    }
                else
                    {
                        do
                            {
                                pp_st_u16(o + 320 /*.v*/ + 0 * 2u, pp_ld_u16(0x8011B57Cu + 0 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 1 * 2u, pp_ld_u16(0x8011B57Cu + 1 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 2 * 2u, pp_ld_u16(0x8011B57Cu + 2 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 3 * 2u, pp_ld_u16(0x8011B57Cu + 3 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 4 * 2u, pp_ld_u16(0x8011B57Cu + 4 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 5 * 2u, pp_ld_u16(0x8011B57Cu + 5 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 6 * 2u, pp_ld_u16(0x8011B57Cu + 6 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 7 * 2u, pp_ld_u16(0x8011B57Cu + 7 * 2u));
                            }
                        while (0);
                    }
            }
        else
            {
                if (pp_ld_s8(0x8014978Cu) == 3 || pp_ld_s8(0x8014978Cu) == 5)
                    {
                        do
                            {
                                pp_st_u16(o + 320 /*.v*/ + 0 * 2u, pp_ld_u16(0x8011B59Cu + 0 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 1 * 2u, pp_ld_u16(0x8011B59Cu + 1 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 2 * 2u, pp_ld_u16(0x8011B59Cu + 2 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 3 * 2u, pp_ld_u16(0x8011B59Cu + 3 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 4 * 2u, pp_ld_u16(0x8011B59Cu + 4 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 5 * 2u, pp_ld_u16(0x8011B59Cu + 5 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 6 * 2u, pp_ld_u16(0x8011B59Cu + 6 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 7 * 2u, pp_ld_u16(0x8011B59Cu + 7 * 2u));
                            }
                        while (0);
                    }
                else
                    {
                        do
                            {
                                pp_st_u16(o + 320 /*.v*/ + 0 * 2u, pp_ld_u16(0x8011B58Cu + 0 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 1 * 2u, pp_ld_u16(0x8011B58Cu + 1 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 2 * 2u, pp_ld_u16(0x8011B58Cu + 2 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 3 * 2u, pp_ld_u16(0x8011B58Cu + 3 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 4 * 2u, pp_ld_u16(0x8011B58Cu + 4 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 5 * 2u, pp_ld_u16(0x8011B58Cu + 5 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 6 * 2u, pp_ld_u16(0x8011B58Cu + 6 * 2u));
                                pp_st_u16(o + 320 /*.v*/ + 7 * 2u, pp_ld_u16(0x8011B58Cu + 7 * 2u));
                            }
                        while (0);
                    }
            }
    }
}

PPRet pp_thunk_car_light_tex_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_light_tex_select(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_light_tex_select = { "car_light_tex_select", 0x8008BEA4u, "ii", 'v', 32, pp_thunk_car_light_tex_select, 'g' };
