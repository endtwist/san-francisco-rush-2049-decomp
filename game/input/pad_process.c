/*
 * pad_process — per-frame processing of the four pads' raw state.
 *
 * For each port: a disconnected pad zeroes its raw sticks and resets its calibration range to 70; a connected pad copies its
 * stick bytes, optionally turns the stick into d-pad bits (beyond -56 / +57, when 0x80149B74[port] is set), resets the range
 * on the reset bit (0x40000), and widens each axis range by 1 (up to 127) while the stick exceeds it. It stores the held word
 * (0x8013FED0), the newly pressed word (0x801403C0), adds those presses to the latch (0x80149B10), keeps the previous word
 * (0x80149B30) and writes the normalised stick floats (0x80140620, x then y per port). The file carries static copies of
 * input_init, controller_poll and pad_stick_scale.
 *
 * ROM: 0x800E7134 (676 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static void pp_controller_poll(void);
static f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);
static void pp_input_init(void);
void pp_pad_process(void);
static void pp_player_mode_set(s32 player, s32 value);
static void pp_player_state_set(s32 player, s32 value);

static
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
        rom_osRecvMesg(0x801497A8u, 0, 1);
        if (LD(reset_last) != 0)
            {
                ST(reset_last, 0);
                ST(last_input, LD(g_tick));
            }
        pp_st_s32(0x80156944u, 0);
        pp_st_s32(0x80149784u, 0);
        pp_st_s32(0x8015694Cu, 0);
        if (LD(g_suppress) != 0)
            {
                ST(g_suppress, (u8)(LD(g_suppress) - 1));
                for (i = 0; i < 4; i++)
                    {
                        pp_st_s32(0x80149B10u + (u32)i * 4u, 0);
                        pp_st_f32(0x80156958u + (u32)i * 8u + 4 /*.unk4*/, 0.0f);
                        pp_st_f32(0x80156958u + (u32)i * 8u + 0 /*.unk0*/, 0.0f);
                        pp_st_s32(0x80143A00u + (u32)i * 4u, 0);
                        pp_st_s32(0x80156978u + (u32)i * 4u, 0);
                        pp_st_s32(0x80156998u + (u32)i * 4u, 0);
                    }
                rom_osSendMesg(0x801497A8u, 0, 0);
                return;
            }
        repeat = LD(repeat_sec);
        for (i = 0; i < 4; i++)
            {
                x = pp_pad_stick_scale(1.0f, (f32)LD(calib, i, range_x), LD(stickb, i, raw_x));
                pp_st_f32(0x80156958u + (u32)i * 8u + 4 /*.unk4*/, pp_pad_stick_scale(1.0f, (f32)LD(calib, i, range_y), LD(stickb, i, raw_y)));
                pp_st_f32(0x80156958u + (u32)i * 8u + 0 /*.unk0*/, x);
                pp_st_s32(0x80156978u + (u32)i * 4u, pp_ld_s32(0x80149B30u + (u32)i * 4u));
                held = pp_ld_s32(0x80156978u + (u32)i * 4u);
                pp_st_s32(0x80156998u + (u32)i * 4u, pp_ld_s32(0x80149B10u + (u32)i * 4u));
                pp_st_s32(0x80149B10u + (u32)i * 4u, 0);
                pp_st_s32(0x80143A00u + (u32)i * 4u, 0);
                if (held != 0)
                    {
                        ST(last_input, LD(g_tick));
                    }
                connected = LD(or_enable, i, enabled);
                if (connected)
                    {
                        pp_st_s32(0x8015694Cu, pp_ld_s32(0x8015694Cu) | pp_ld_s32(0x80156998u + (u32)i * 4u));
                        pp_st_s32(0x80156944u, pp_ld_s32(0x80156944u) | held);
                    }
                for (b = 0; b < 32; b++)
                    {
                        if (b != 0)
                            {
                                mask = (u32)(1 << b);
                                if ((u32)held & mask)
                                    {
                                        if (pp_ld_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u) == 0 || (u32)pp_f2i_s32(repeat * LD(ticks_per_sec)) < (u32)LD(g_tick) - pp_ld_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u))
                                            {
                                                pp_st_s32(0x80143A00u + (u32)i * 4u, (s32)((u32)pp_ld_s32(0x80143A00u + (u32)i * 4u) | mask));
                                                pp_st_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u, (u32)LD(g_tick));
                                            }
                                    }
                                else
                                    {
                                        pp_st_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u, 0);
                                    }
                            }
                    }
                if (connected)
                    {
                        pp_st_s32(0x80149784u, pp_ld_s32(0x80149784u) | pp_ld_s32(0x80143A00u + (u32)i * 4u));
                    }
            }
        rom_osSendMesg(0x801497A8u, 0, 0);
    }
}

static
f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw)
{
    {
        f32 v;
        v = ((f32)raw * range) / calib;
        if (v < -range)
            {
                v = -range;
            }
        else
            if (range < v)
                {
                    v = range;
                }
        return v;
    }
}

static
void pp_input_init(void)
{
    {
        if (LD(init_done) == 0)
            {
                pp_player_state_set(-1, 1);
                pp_player_mode_set(-1, 1);
            }
        ST(init_done, 1);
        pp_st_s8(0x80149AFEu, 70);
        pp_st_s8(0x80149AFFu, 70);
        pp_st_s8(0x80149AFCu, 70);
        pp_st_s8(0x80149AFDu, 70);
        pp_st_s8(0x80149AFAu, 70);
        pp_st_s8(0x80149AFBu, 70);
        pp_st_s8(0x80149AF8u, 70);
        if (LD(mutex_made) == 0)
            {
                pp_st_s8(0x80149AF9u, 70);
                ST(mutex_made, 1);
                rom_osCreateMesgQueue(0x801497A8u, 0x80152730u, 1);
                rom_osSendMesg(0x801497A8u, 0, 0);
            }
        if (LD(g_bitpattern) == 128)
            {
                do
                    {
                        pp_spin();   /* ROM: lbu t9 / beql t9,v0,self, ended by another thread (pp_spin_hook) */
                    }
                while (LD(g_bitpattern) == 128);
            }
        pp_controller_poll();
    }
}

void pp_pad_process(void)
{
    {
        u32 var_t3;
        f32 temp_f0;
        u32 var_a2;
        u32 var_s0;
        u32 var_t1;
        u32 var_t2;
        u32 var_t5;
        s32 temp_v0;
        s32 var_t0;
        s32 var_v1;
        u32 var_a1;
        u32 var_a3;
        if (LD(init_done) == 0)
            {
                pp_input_init();
            }
        rom_osRecvMesg(0x801497A8u, 0, 1);
        var_t3 = 0x80140620u;
        var_s0 = 0x8013FED0u;
        var_t5 = 0x801403C0u;
        var_t2 = 0x80149B10u;
        var_t1 = 0x80149B30u;
        var_a1 = 0x80149AF8u;
        var_a2 = 0x80149B50u;
        var_a3 = 0x80156CF0u;
        var_t0 = 0;
        do
            {
                var_v1 = 0;
                if ((s8)pp_ld_u8(var_a3 + 0 * 1u) == 0)
                    {
                        STR(split_view_bounds_x, var_a2, range_x, 0);
                        STR(split_view_bounds_x, var_a2, range_y, 0);
                        STR(split_view_bounds_x, var_a1, range_x, 70);
                        STR(split_view_bounds_x, var_a1, range_y, 70);
                    }
                else
                    {
                        var_v1 = pp_ld_s32(var_a3 + 4 * 1u);
                        STR(split_view_bounds_x, var_a2, range_x, pp_ld_s8(var_a3 + 8 * 1u));
                        STR(split_view_bounds_x, var_a2, range_y, pp_ld_s8(var_a3 + 9 * 1u));
                        if (LD(stick_dpad, var_t0, enabled) != 0)
                            {
                                if (LDR(split_view_bounds_x, var_a2, range_x) < -56)
                                    {
                                        var_v1 = var_v1 | 4096;
                                    }
                                if (LDR(split_view_bounds_x, var_a2, range_x) >= 57)
                                    {
                                        var_v1 = var_v1 | 8192;
                                    }
                                if (LDR(split_view_bounds_x, var_a2, range_y) < -56)
                                    {
                                        var_v1 = var_v1 | 2048;
                                    }
                                if (LDR(split_view_bounds_x, var_a2, range_y) >= 57)
                                    {
                                        var_v1 = var_v1 | 1024;
                                    }
                            }
                        if (var_v1 & 262144)
                            {
                                STR(split_view_bounds_x, var_a1, range_x, 70);
                                STR(split_view_bounds_x, var_a1, range_y, 70);
                            }
                        if ((LDR(split_view_bounds_x, var_a1, range_x) < LDR(split_view_bounds_x, var_a2, range_x) || LDR(split_view_bounds_x, var_a2, range_x) < -LDR(split_view_bounds_x, var_a1, range_x)) && LDR(split_view_bounds_x, var_a1, range_x) < 127)
                            {
                                STR(split_view_bounds_x, var_a1, range_x, (s8)(LDR(split_view_bounds_x, var_a1, range_x) + 1));
                            }
                        if ((LDR(split_view_bounds_x, var_a1, range_y) < LDR(split_view_bounds_x, var_a2, range_y) || LDR(split_view_bounds_x, var_a2, range_y) < -LDR(split_view_bounds_x, var_a1, range_y)) && LDR(split_view_bounds_x, var_a1, range_y) < 127)   /* b15g fix: y range byte +1 (ROM 0x800E72D8..0x800E731C) */
                            {
                                STR(split_view_bounds_x, var_a1, range_y, (s8)(LDR(split_view_bounds_x, var_a1, range_y) + 1));
                            }
                    }
                pp_st_s32(var_s0, var_v1);
                temp_v0 = (pp_ld_s32(var_t1) ^ var_v1) & var_v1;
                pp_st_s32(var_t2, pp_ld_s32(var_t2) | temp_v0);
                pp_st_s32(var_t1, var_v1);
                pp_st_s32(var_t5, temp_v0);
                STR(scenery_off_6, var_t3, stick_x, pp_pad_stick_scale(1.0f, (f32)LDR(split_view_bounds_x, var_a1, range_x), LDR(split_view_bounds_x, var_a2, range_x)));
                temp_f0 = pp_pad_stick_scale(1.0f, (f32)LDR(split_view_bounds_x, var_a1, range_y), LDR(split_view_bounds_x, var_a2, range_y));
                var_t0 = var_t0 + 1;
                var_a3 += 16 * 1u;
                var_a2 = var_a2 + 2 * 1u;
                var_a1 += 2 * 1u;
                var_t1 = var_t1 + 1 * 4u;
                var_t2 = var_t2 + 1 * 4u;
                var_t5 = var_t5 + 1 * 4u;
                var_s0 = var_s0 + 1 * 4u;
                var_t3 = var_t3 + 8;   /* ROM 0x800E7398 addiu t3,t3,8 */
                pp_st_f32(var_t3 - 4u, temp_f0);              /* ROM 0x800E73A0 swc1 f0,-4(t3) (delay slot) */
            }
        while (var_t0 != 4);
        rom_osSendMesg(0x801497A8u, 0, 0);
    }
}

PPRet pp_thunk_pad_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pad_process();
    return r;
}
const PPPortInfo pp_info_pad_process = { "pad_process", 0x800E7134u, "", 'v', 32, pp_thunk_pad_process, 'g' };

static
void pp_player_mode_set(s32 player, s32 value)
{
    {
        s32 i;
        if (player == -1)
            {
                for (i = 0; i < 4; i++)
                    {
                        ST(stick_dpad, i, enabled, (s8)value);
                    }
            }
        else
            if (player < 4)
                {
                    ST(stick_dpad, player, enabled, (s8)value);
                }
    }
}

static
void pp_player_state_set(s32 player, s32 value)
{
    {
        s32 i;
        if (player == -1)
            {
                for (i = 0; i < 4; i++)
                    {
                        ST(or_enable, i, enabled, (s8)value);
                    }
            }
        else
            if (player < 4)
                {
                    ST(or_enable, player, enabled, (s8)value);
                }
    }
}
