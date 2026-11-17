/*
 * car_controls — per-frame car control update from the players' bindings.
 *
 * For each of the num_humans player records (0x8014A118) with a car (0x8014A250 + 2056 * car), unless the walker is disabled
 * (0x801170FC) or game state bit 8 is set, it runs car_pedal_input, car_steer_input and car_manual_gear_update, then sets the
 * car's byte +0x731 (map slot 9 held, off in race kind 2 or when frozen) and +0x732 (map slot 6 pressed this frame, off in race
 * kind 6 or when frozen). car_manual_gear_update (ROM 0x800E6AE8) is the gear step: reverse button forces gear -1, the gear
 * down/up buttons (map slots 4, 3) step within 1..4, and leaving reverse or gear 0 picks a gear from the car's speed
 * (thresholds 0x33, 0x51, 0x6F of speed / 4). car_steer_input and car_pedal_input here are static copies of the ports in
 * car_steer_input.c and car_pedal_input.c.
 *
 * ROM: 0x800E681C (716 bytes)  car_controls
 * ROM: 0x800E6AE8 (8 bytes)  car_manual_gear_update (called from car_controls)
 */
#include "pp_rt.h"

static void pp_car_steer_input(u32 st, u32 in);
static void pp_car_pedal_input(u32 st, u32 in);
void pp_car_controls(void);
static void pp_car_manual_gear_update(u32 st, u32 in);

static
void pp_car_steer_input(u32 st, u32 in)
{
    {
        f32 x;
        f32 q;
        f32 d;
        f32 prev;
        if (pp_ld_s8(0x8013FECBu) != 0)
            {
                pp_st_f32(st + 1824 /*.steer*/, 0.0f);
                return;
            }
        x = pp_ld_f32(0x80140620u + pp_ld_u8(in + 1 /*.pad*/) * 8u + 0 * 4u);
        prev = pp_ld_f32(st + 1824 /*.steer*/);
        if (pp_ld_u32(in + 24 /*.map*/ + 2 * 4u) == 25)
            {
                if (x < pp_ld_f32(0x80124498u))
                    {
                        f32 c = pp_ld_f32(0x8012449Cu);
                        x = x + c;
                    }
                else
                    if (pp_ld_f32(0x801244A0u) < x)
                        {
                            x = x - pp_ld_f32(0x801244A0u);
                        }
                    else
                        {
                            x = (f32)0.0;
                        }
            }
        else
            {
                x = ((x >= 0.0f ? x : -x) * (x >= 0.0f ? x : -x)) * x;
            }
        q = x * 127.0f;
        x = (f32)pp_f2i_s32(q < 0.0f ? q - 0.5f : q + 0.5f) / (f32)127;
        d = x - prev;
        if (pp_ld_f32(0x801244A4u) < d)
            {
                prev = x;
            }
        else
            if (d < pp_ld_f32(0x801244A8u))
                {
                    prev = x;
                }
        if ((pp_ld_s8(0x80151AD8u) != 0 || pp_ld_s8(0x80140A04u) != 0) && (pp_ld_s8(0x80151AD8u) == 0 || pp_ld_s8(0x80140A04u) == 0 || pp_ld_s8(0x8013F1D9u) != 0))
            {
                prev = -prev;
            }
        pp_st_f32(st + 1824 /*.steer*/, prev);
    }
}

static
void pp_car_pedal_input(u32 st, u32 in)
{
    {
        f32 q;
        if (pp_ld_s8(0x8013FECBu) != 0)
            {
                pp_st_f32(st + 1836 /*.throttle*/, 0.0f);
                pp_st_f32(st + 1832 /*.brake*/, 0.0f);
                return;
            }
        if (pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 19 || pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 25)
            {
                pp_st_f32(st + 1836 /*.throttle*/, pp_ld_f32(0x80140620u + pp_ld_u8(in + 1 /*.pad*/) * 8u + 1 * 4u));
                if (pp_ld_f32(st + 1836 /*.throttle*/) < 0.0f)
                    {
                        pp_st_f32(st + 1836 /*.throttle*/, 0.0f);
                    }
            }
        else
            if (pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 21)
                {
                    pp_st_f32(st + 1836 /*.throttle*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 12 /*.throttle*/) / 255.0f);
                }
            else
                if (pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 22)
                    {
                        pp_st_f32(st + 1836 /*.throttle*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 13 /*.brake*/) / 255.0f);
                    }
                else
                    if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 0 * 4u))
                        {
                            pp_st_f32(st + 1836 /*.throttle*/, 1.0f);
                        }
                    else
                        {
                            pp_st_f32(st + 1836 /*.throttle*/, 0.0f);
                        }
        if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 5 * 4u))
            {
                pp_st_f32(st + 1836 /*.throttle*/, 1.0f);
            }
        if (pp_ld_s8(0x8013F2FCu) != 0)
            {
                pp_st_f32(st + 1832 /*.brake*/, 0.0f);
            }
        else
            if (pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 19 || pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 25)
                {
                    pp_st_f32(st + 1832 /*.brake*/, -pp_ld_f32(0x80140620u + pp_ld_u8(in + 1 /*.pad*/) * 8u + 1 * 4u));
                    if (pp_ld_f32(st + 1832 /*.brake*/) < pp_ld_f32(0x801244ACu))
                        {
                            pp_st_f32(st + 1832 /*.brake*/, 0.0f);
                        }
                }
            else
                if (pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 21)
                    {
                        pp_st_f32(st + 1832 /*.brake*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 12 /*.throttle*/) / 255.0f);
                    }
                else
                    if (pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 22)
                        {
                            pp_st_f32(st + 1832 /*.brake*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 13 /*.brake*/) / 255.0f);
                        }
                    else
                        if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 1 * 4u))
                            {
                                pp_st_f32(st + 1832 /*.brake*/, 1.0f);
                            }
                        else
                            {
                                pp_st_f32(st + 1832 /*.brake*/, 0.0f);
                            }
        if (pp_ld_f32(st + 1836 /*.throttle*/) * 15.0f < 0.0f)
            {
                q = pp_ld_f32(st + 1836 /*.throttle*/) * 15.0f - 0.5f;
            }
        else
            {
                q = pp_ld_f32(st + 1836 /*.throttle*/) * 15.0f + 0.5f;
            }
        pp_st_f32(st + 1836 /*.throttle*/, (f32)pp_f2i_s32(q) / (f32)15);
        if (pp_ld_f32(st + 1832 /*.brake*/) * 15.0f < 0.0f)
            {
                q = pp_ld_f32(st + 1832 /*.brake*/) * 15.0f - 0.5f;
            }
        else
            {
                q = pp_ld_f32(st + 1832 /*.brake*/) * 15.0f + 0.5f;
            }
        pp_st_f32(st + 1832 /*.brake*/, (f32)pp_f2i_s32(q) / (f32)15);
    }
}

void pp_car_controls(void)
{
    {
        u32 in;
        u32 st;
        s32 i;
        in = 0x8014A118u;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++, ({ u32 _o = in; in += 76u; _o; }))
            {
                st = 0x8014A250u + pp_ld_u8(in + 0 /*.player*/) * 2056u;
                if (pp_ld_s32(0x801170FCu) != 0 || (pp_ld_s32(0x801174B4u) & 8))
                    {
                        continue;
                    }
                pp_car_pedal_input(st, in);
                pp_car_steer_input(st, in);
                pp_car_manual_gear_update(st, in);
                if (pp_ld_s32(0x8014A110u) != 2 && pp_ld_s8(0x8013FECBu) == 0 && (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 9 * 4u)))
                    {
                        pp_st_s8(st + 1841 /*.button3C*/, 1);
                    }
                else
                    {
                        pp_st_s8(st + 1841 /*.button3C*/, 0);
                    }
                if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s8(0x8013FECBu) == 0 && (pp_ld_u32(0x801403C0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 6 * 4u)))
                    {
                        pp_st_s8(st + 1842 /*.button30*/, 1);
                        continue;
                    }
                else
                    {
                        pp_st_s8(st + 1842 /*.button30*/, 0);
                    }
            }
    }
}

PPRet pp_thunk_car_controls(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_controls();
    return r;
}
const PPPortInfo pp_info_car_controls = { "car_controls", 0x800E681Cu, "", 'v', 32, pp_thunk_car_controls, 'g' };

static
void pp_car_manual_gear_update(u32 st, u32 in)
{
    {
        s32 speed;
        if (pp_ld_s8(st + 1600 /*.autoGear*/) != 0)
            {
                return;
            }
        if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(st + 1990 /*.car*/) * 952u + 857 /*.f359*/) > 0 || pp_ld_s8(0x8013FECBu) != 0)
            {
                return;
            }
        if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 5 * 4u))
            {
                pp_st_s8(st + 1840 /*.gear*/, -1);
                return;
            }
        if (pp_ld_u32(0x801403C0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 4 * 4u))
            {
                if (({ u32 _t1 = st + 1840 /*.gear*/; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o - 1); pp_st_s8(_t1, _n); _n; }) <= 0)
                    {
                        pp_st_s8(st + 1840 /*.gear*/, 1);
                    }
                return;
            }
        if (pp_ld_u32(0x801403C0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 3 * 4u))
            {
                pp_st_s8(st + 1840 /*.gear*/, (s8)(pp_ld_s8(st + 1840 /*.gear*/) + 1));
                if (pp_ld_s8(st + 1840 /*.gear*/) >= 5)
                    {
                        pp_st_s8(st + 1840 /*.gear*/, 4);
                    }
                if (pp_ld_s8(st + 1840 /*.gear*/) != 0)
                    {
                        return;
                    }
            }
        else
            if (pp_ld_s8(st + 1840 /*.gear*/) >= 0)
                {
                    return;
                }
        speed = pp_ld_s16(0x80152818u + (u32)pp_ld_s16(st + 1990 /*.car*/) * 952u + 248 /*.speed*/) >> 2;
        if (speed >= 111)
            {
                pp_st_s8(st + 1840 /*.gear*/, 4);
            }
        else
            if (speed >= 81)
                {
                    pp_st_s8(st + 1840 /*.gear*/, 3);
                }
            else
                if (speed >= 51)
                    {
                        pp_st_s8(st + 1840 /*.gear*/, 2);
                    }
                else
                    {
                        pp_st_s8(st + 1840 /*.gear*/, 1);
                    }
    }
}
