/*
 * input — controller path: pad read, stick calibration, game-side poll, car controls.
 *
 * Hand-written version working on the RDRAM mirror at the ROM's own addresses: in_pad_read (the part of pad_read after
 * osContGetReadData: remap buttons, connected flags), in_pad_process (stick to d-pad, calibration, edges, normalised
 * sticks), in_controller_poll (game snapshot and 12-tick auto-repeat), in_process_inputs (copy into the player records),
 * in_car_pedals, in_car_steer and in_car_controls. Also in_seed_rdram, which writes the ROM data constants (button remap
 * table, steering constants, repeat delay, tick rate) into the mirror for host runs. All arithmetic is single precision;
 * float to integer casts truncate like the ROM.
 *
 * ROM: 0x800C9590 (76 bytes)  pad_stick_scale
 * ROM: 0x800E7038 (252 bytes)  input_init
 * ROM: 0x800E73D8 (596 bytes)  pad_read (the part after osContGetReadData)
 * ROM: 0x800E7134 (676 bytes)  pad_process
 * ROM: 0x800C95DC (928 bytes)  controller_poll
 * ROM: 0x800C997C (356 bytes)  process_inputs
 * ROM: 0x800E6460 (956 bytes)  car_pedal_input
 * ROM: 0x800E627C (484 bytes)  car_steer_input
 * ROM: 0x800E681C (716 bytes)  car_controls
 */
#include "input.h"

/* RDRAM 0x8011FAD4, 19 words (dump full_00300 of run2 and rdram_race2_true.bin) */
const u32 in_rom_remap[19] = {
    0x1000, 0x8000, 0x4000, 0x0000, 0x0000, 0x0000, 0x0000, 0x2000, 0x0020, 0x0010,
    0x0800, 0x0400, 0x0200, 0x0100, 0x0008, 0x0004, 0x0002, 0x0001, 0x0080,
};
/* RDRAM 0x80124498.. (same dumps): -0.05, 0.05, 0.05, 0.01, -0.01, then 0.2 @0x801244AC */
static const u32 in_rom_steer_bits[6] = {
    0xBD4CCCCDu, 0x3D4CCCCDu, 0x3D4CCCCDu, 0x3C23D70Au, 0xBC23D70Au, 0x3E4CCCCDu,
};

void in_seed_rdram(void)
{
    for (u32 i = 0; i < 19; i++) gc_w32(IN_A_REMAP + i * 4, in_rom_remap[i]);
    for (u32 i = 0; i < 6; i++) gc_w32(IN_A_STEER_K + i * 4, in_rom_steer_bits[i]);
    gc_w32(IN_A_REPEAT_SEC, 0x3E4CCCCDu);     /* 0.2f  */
    gc_w32(IN_A_TICKS_PER_SEC, 0x42700000u);  /* 60.0f */
}

InContPad in_pad_from_m64p(u32 v)
{
    InContPad p;
    u16 b = (u16)(v & 0xFFFF);
    p.button = (u16)((b >> 8) | (b << 8));
    p.stick_x = (s8)((v >> 16) & 0xFF);
    p.stick_y = (s8)((v >> 24) & 0xFF);
    p.errnum = 0;
    return p;
}

/* ---- 0x800C9590 (18 instrs) -------------------------------------------- */
f32 in_stick_normalize(s32 raw, f32 scale, f32 range)
{
    f32 neg = -scale;
    f32 v = ((f32)raw * scale) / range;
    if (v < neg) return neg;
    if (scale < v) return scale;
    return v;
}

/* ---- 0x800E7038 input_init --------------------------------------------- */
void in_input_init(void)
{
    if (gc_rs8(IN_A_INIT_DONE) == 0) {
        /* jal 0x800C9158(-1,1); jal 0x800C84C0(-1,1) — not decompiled */
        GC_STUB("input_init: 0x800C9158(-1,1) / 0x800C84C0(-1,1) not decompiled (callees outside input path)");
    }
    gc_w8(IN_A_INIT_DONE, 1);
    for (u32 i = 0; i < 8; i++) gc_w8(IN_A_CALIB + i, 0x46);
    if (gc_rs8(IN_A_MUTEX_MADE) == 0) {
        gc_w8(IN_A_MUTEX_MADE, 1);
        /* osCreateMesgQueue(0x801497A8, 0x80152730, 1) + osSendMesg: input mutex.
         * Host is single-threaded; the mutex has no observable effect. */
    }
    /* ROM spins while [0x80111950] == 0x80 (osContInit bit pattern sentinel);
     * the host never presents that value. */
    in_controller_poll();
}

/* ---- 0x800E73D8 pad_read (post-I/O part) -------------------------------- */
s32 in_pad_read(const InContPad pads_in[4], const u8* status_errno)
{
    InContPad pads[4];
    for (int i = 0; i < 4; i++) pads[i] = pads_in[i];

    /* SI queue creation (0x8011194C) and the 0x801497D0 SI mutex: host no-op. */
    u8 c = (u8)(gc_r8(IN_A_REQUERY_CNT) + 1);
    gc_w8(IN_A_REQUERY_CNT, c);
    if (c == 30) {
        gc_w8(IN_A_REQUERY_CNT, 0);
        /* osContStartQuery + osContGetQuery(0x80149440); then jal 0x800A43FC */
        if (status_errno)
            for (u32 i = 0; i < 4; i++) gc_w8(IN_A_CONT_STATUS + i * 4 + 3, status_errno[i]);
        GC_STUB("pad_read: 0x800A43FC (called after each 30-read status query) not decompiled");
    }
    /* osContStartReadData / osContGetReadData: done by the host caller */

    for (u32 i = 0; i < 4; i++) {
        u32 a = IN_A_PAD + i * 0x10;
        u8 st_err = gc_r8(IN_A_CONT_STATUS + i * 4 + 3);
        if ((st_err & 8) || (pads[i].errnum & 8)) {
            if (gc_rs8(a + IN_PAD_CONNECTED) != 0) gc_w8(a + IN_PAD_CONNECTED, 0);
        } else {
            if (gc_rs8(a + IN_PAD_CONNECTED) == 0) gc_w8(a + IN_PAD_CONNECTED, 1);
        }
        if (gc_rs8(a + IN_PAD_CONNECTED) == 0) {
            pads[i].stick_y = 0;
            pads[i].button = 0;
            pads[i].stick_x = pads[i].stick_y;
        }
        gc_w32(a + IN_PAD_BUTTONS, 0);
        s8 sy = pads[i].stick_y;
        u32 raw = pads[i].button;
        for (u32 b = 0; b < 19; b++) {
            if (gc_r32(IN_A_REMAP + b * 4) & raw)
                gc_w32(a + IN_PAD_BUTTONS, gc_r32(a + IN_PAD_BUTTONS) | (1u << b));
        }
        gc_w8(a + IN_PAD_SX, (u8)pads[i].stick_x);
        gc_w8(a + IN_PAD_SY, (u8)sy);
        gc_w8(a + 0xA, 0); gc_w8(a + 0xB, 0); gc_w8(a + 0xC, 0); gc_w8(a + 0xD, 0);
    }
    in_pad_process();
    return 1;
}

/* ---- 0x800E7134 pad_process -------------------------------------------- */
void in_pad_process(void)
{
    if (gc_rs8(IN_A_INIT_DONE) == 0) in_input_init();
    /* osRecvMesg(0x801497A8) input mutex: host no-op */
    for (u32 i = 0; i < 4; i++) {
        u32 pad = IN_A_PAD + i * 0x10;
        u32 sb = IN_A_STICKB + i * 2;
        u32 cal = IN_A_CALIB + i * 2;
        u32 v1 = 0;
        if (gc_rs8(pad + IN_PAD_CONNECTED) == 0) {
            gc_w8(sb, 0); gc_w8(sb + 1, 0);
            gc_w8(cal, 0x46); gc_w8(cal + 1, 0x46);
        } else {
            v1 = gc_r32(pad + IN_PAD_BUTTONS);
            gc_w8(sb, gc_r8(pad + IN_PAD_SX));
            gc_w8(sb + 1, gc_r8(pad + IN_PAD_SY));
            if (gc_rs8(IN_A_STICK_DPAD + i) != 0) {
                if (gc_rs8(sb) < -56)     v1 |= IN_B_DL;
                if (!(gc_rs8(sb) < 57))   v1 |= IN_B_DR;
                if (gc_rs8(sb + 1) < -56) v1 |= IN_B_DD;
                if (!(gc_rs8(sb + 1) < 57)) v1 |= IN_B_DU;
            }
            if (v1 & IN_B_RST) { gc_w8(cal, 0x46); gc_w8(cal + 1, 0x46); }
            for (u32 ax = 0; ax < 2; ax++) {
                s8 r = gc_rs8(cal + ax), s = gc_rs8(sb + ax);
                if ((r < s || s < -r) && gc_rs8(cal + ax) < 127)
                    gc_w8(cal + ax, (u8)(gc_rs8(cal + ax) + 1));
            }
        }
        u32 prev = gc_r32(IN_A_PREV + i * 4);
        u32 latch = gc_r32(IN_A_LATCH + i * 4);
        gc_w32(IN_A_CUR + i * 4, v1);
        u32 edge = (prev ^ v1) & v1;
        gc_w32(IN_A_LATCH + i * 4, latch | edge);
        gc_w32(IN_A_PREV + i * 4, v1);
        gc_w32(IN_A_EDGE + i * 4, edge);
        gc_wf32(IN_A_FSTICK + i * 8, in_stick_normalize(gc_rs8(sb), 1.0f, (f32)gc_rs8(cal)));
        gc_wf32(IN_A_FSTICK + i * 8 + 4, in_stick_normalize(gc_rs8(sb + 1), 1.0f, (f32)gc_rs8(cal + 1)));
    }
    /* osSendMesg(0x801497A8) */
}

/* ---- 0x800C95DC controller_poll ---------------------------------------- */
void in_controller_poll(void)
{
    /* osRecvMesg(0x801497A8) */
    if (gc_rs8(IN_A_RESET_LAST) != 0) {
        gc_w8(IN_A_RESET_LAST, 0);
        gc_w32(IN_A_LAST_INPUT, gc_r32(IN_A_TICK));
    }
    gc_w32(IN_A_ANY_CUR, 0);
    gc_w32(IN_A_ANY_REPEAT, 0);
    gc_w32(IN_A_ANY_EDGE, 0);
    u8 sup = gc_r8(IN_A_SUPPRESS);
    if (sup != 0) {
        gc_w8(IN_A_SUPPRESS, (u8)(sup - 1));
        for (u32 i = 0; i < 4; i++) {
            gc_w32(IN_A_LATCH + i * 4, 0);
            gc_wf32(IN_A_G_STICK + i * 8, 0.0f);
            gc_wf32(IN_A_G_STICK + i * 8 + 4, 0.0f);
            gc_w32(IN_A_G_REPEAT + i * 4, 0);
            gc_w32(IN_A_G_CUR + i * 4, 0);
            gc_w32(IN_A_G_EDGE + i * 4, 0);
        }
        return;
    }
    f32 rep_sec = gc_rf32(IN_A_REPEAT_SEC);
    for (u32 i = 0; i < 4; i++) {
        u32 sb = IN_A_STICKB + i * 2, cal = IN_A_CALIB + i * 2;
        f32 sx = in_stick_normalize(gc_rs8(sb), 1.0f, (f32)gc_rs8(cal));
        f32 sy = in_stick_normalize(gc_rs8(sb + 1), 1.0f, (f32)gc_rs8(cal + 1));
        u32 latch = gc_r32(IN_A_LATCH + i * 4);
        gc_wf32(IN_A_G_STICK + i * 8, sx);
        gc_w32(IN_A_G_CUR + i * 4, gc_r32(IN_A_PREV + i * 4));
        u32 cur = gc_r32(IN_A_G_CUR + i * 4);
        gc_wf32(IN_A_G_STICK + i * 8 + 4, sy);
        gc_w32(IN_A_LATCH + i * 4, 0);
        gc_w32(IN_A_G_REPEAT + i * 4, 0);
        gc_w32(IN_A_G_EDGE + i * 4, latch);
        if (cur != 0) gc_w32(IN_A_LAST_INPUT, gc_r32(IN_A_TICK));
        s8 en = gc_rs8(IN_A_OR_ENABLE + i);
        if (en) {
            gc_w32(IN_A_ANY_EDGE, gc_r32(IN_A_ANY_EDGE) | gc_r32(IN_A_G_EDGE + i * 4));
            gc_w32(IN_A_ANY_CUR, gc_r32(IN_A_ANY_CUR) | cur);
        }
        for (u32 b = 1; b < 32; b++) {        /* bit 0 (START) never repeats */
            u32 m = 1u << b;
            u32 ts = IN_A_REPEAT_TS + i * 0x80 + b * 4;
            if (!(cur & m)) { gc_w32(ts, 0); continue; }
            u32 t0 = gc_r32(ts);
            if (t0 != 0) {
                u32 delay = (u32)(s32)(rep_sec * gc_rf32(IN_A_TICKS_PER_SEC));
                if (!(delay < gc_r32(IN_A_TICK) - t0)) continue;   /* sltu */
            }
            gc_w32(IN_A_G_REPEAT + i * 4, gc_r32(IN_A_G_REPEAT + i * 4) | m);
            gc_w32(ts, gc_r32(IN_A_TICK));
        }
        if (en) gc_w32(IN_A_ANY_REPEAT, gc_r32(IN_A_ANY_REPEAT) | gc_r32(IN_A_G_REPEAT + i * 4));
    }
    /* osSendMesg(0x801497A8) */
}

/* ---- 0x800C997C process_inputs ----------------------------------------- */
void in_process_inputs(void)
{
    in_controller_poll();
    for (s32 r = 0; r < 4; r++) {
        u32 rec = IN_A_REC + (u32)r * IN_REC_STRIDE;
        u8 port = gc_r8(rec + IN_REC_PORT);
        if (port == 5 || !(r < gc_rs16(IN_A_NPLAYERS))) {
            gc_w32(rec + IN_REC_CUR, 0);
            gc_w32(rec + IN_REC_EDGE, 0);
            gc_w32(rec + IN_REC_REPEAT, 0);
            gc_wf32(rec + IN_REC_SX, 0.0f);
            gc_wf32(rec + IN_REC_SY, 0.0f);
        } else {
            gc_w32(rec + IN_REC_CUR, gc_r32(IN_A_G_CUR + port * 4u));
            gc_w32(rec + IN_REC_EDGE, gc_r32(IN_A_G_EDGE + port * 4u));
            gc_w32(rec + IN_REC_REPEAT, gc_r32(IN_A_G_REPEAT + port * 4u));
            gc_wf32(rec + IN_REC_SX, gc_rf32(IN_A_G_STICK + port * 8u));
            gc_wf32(rec + IN_REC_SY, gc_rf32(IN_A_G_STICK + port * 8u + 4));
        }
    }
}

/* q = trunc(v*k +/- 0.5) / k  (0x800E674C.., 0x800E6374..) */
static f32 in_quant(f32 v, f32 k)
{
    f32 g = v * k;
    f32 r = g < 0.0f ? v * k - 0.5f : v * k + 0.5f;
    return (f32)(s32)r / k;
}

static f32 in_pedal_value(u32 type, u8 port, int is_brake)
{
    if (type == 0x13 || type == 0x19) {
        f32 y = gc_rf32(IN_A_FSTICK + port * 8u + 4);
        return is_brake ? -y : y;
    }
    if (type == 0x15) return (f32)gc_r8(IN_A_PAD + port * 0x10u + IN_PAD_PEDAL_C) / 255.0f;
    if (type == 0x16) return (f32)gc_r8(IN_A_PAD + port * 0x10u + IN_PAD_PEDAL_D) / 255.0f;
    return (type & gc_r32(IN_A_CUR + port * 4u)) ? 1.0f : 0.0f;
}

/* ---- 0x800E6460 car_pedals --------------------------------------------- */
void in_car_pedals(u32 car, u32 rec)
{
    if (gc_rs8(IN_A_FREEZE_CTRL) != 0) {
        gc_wf32(car + IN_CAR_GAS, 0.0f);
        gc_wf32(car + IN_CAR_BRAKE, 0.0f);
        return;
    }
    u8 port = gc_r8(rec + IN_REC_PORT);
    u32 gt = gc_r32(rec + IN_REC_GAS);
    gc_wf32(car + IN_CAR_GAS, in_pedal_value(gt, port, 0));
    if ((gt == 0x13 || gt == 0x19) && gc_rf32(car + IN_CAR_GAS) < 0.0f)
        gc_wf32(car + IN_CAR_GAS, 0.0f);
    if (gc_r32(rec + IN_REC_REVERSE) & gc_r32(IN_A_CUR + port * 4u))
        gc_wf32(car + IN_CAR_GAS, 1.0f);

    if (gc_rs8(IN_A_NO_BRAKE) != 0) {
        gc_wf32(car + IN_CAR_BRAKE, 0.0f);
    } else {
        u32 bt = gc_r32(rec + IN_REC_BRAKE);
        gc_wf32(car + IN_CAR_BRAKE, in_pedal_value(bt, port, 1));
        if ((bt == 0x13 || bt == 0x19) && gc_rf32(car + IN_CAR_BRAKE) < gc_rf32(IN_A_BRAKE_MIN))
            gc_wf32(car + IN_CAR_BRAKE, 0.0f);
    }
    gc_wf32(car + IN_CAR_GAS, in_quant(gc_rf32(car + IN_CAR_GAS), 15.0f));
    gc_wf32(car + IN_CAR_BRAKE, in_quant(gc_rf32(car + IN_CAR_BRAKE), 15.0f));
}

/* ---- 0x800E627C car_steer ---------------------------------------------- */
void in_car_steer(u32 car, u32 rec)
{
    if (gc_rs8(IN_A_FREEZE_CTRL) != 0) { gc_wf32(car + IN_CAR_STEER, 0.0f); return; }
    u8 port = gc_r8(rec + IN_REC_PORT);
    f32 s = gc_rf32(IN_A_FSTICK + port * 8u);
    f32 prev = gc_rf32(car + IN_CAR_STEER);
    if (gc_r32(rec + IN_REC_STEER) == 0x19) {
        if (s < gc_rf32(IN_A_STEER_K + 0))      s = s + gc_rf32(IN_A_STEER_K + 4);
        else if (gc_rf32(IN_A_STEER_K + 8) < s) s = s - gc_rf32(IN_A_STEER_K + 8);
        else s = 0.0f;
    } else {
        f32 a = 0.0f <= s ? s : -s;
        f32 b = 0.0f <= s ? s : -s;
        s = (b * a) * s;
    }
    f32 q = in_quant(s, 127.0f);
    f32 d = q - prev;
    f32 out = prev;
    if (gc_rf32(IN_A_STEER_K + 12) < d) out = q;
    else if (d < gc_rf32(IN_A_STEER_K + 16)) out = q;
    s8 ma = gc_rs8(IN_A_MIRROR_A), mb = gc_rs8(IN_A_MIRROR_B);
    int neg;
    if (ma == 0) neg = mb != 0;
    else if (mb == 0) neg = 1;
    else neg = gc_rs8(IN_A_MIRROR_C) != 0;
    gc_wf32(car + IN_CAR_STEER, neg ? -out : out);
}

/* ---- 0x800E681C car_controls ------------------------------------------- */
void in_car_controls(void)
{
    s16 n = gc_rs16(IN_A_NPLAYERS);
    for (s32 r = 0; r < n; r++, n = gc_rs16(IN_A_NPLAYERS)) {
        u32 rec = IN_A_REC + (u32)r * IN_REC_STRIDE;
        u32 car = IN_A_CARS + gc_r8(rec + IN_REC_CAR) * IN_CAR_STRIDE;
        if (gc_r32(IN_A_WALK_DISABLE) != 0) continue;
        if (gc_r32(IN_A_GSTATE) & 8) continue;
        in_car_pedals(car, rec);
        in_car_steer(car, rec);
        u8 port = gc_r8(rec + IN_REC_PORT);
        u32 cur = gc_r32(IN_A_CUR + port * 4u);
        if (gc_rs8(car + IN_CAR_640) == 0 &&
            !(gc_rs8(IN_A_GAME_CAR + (u32)gc_rs16(car + IN_CAR_GCAR) * IN_GAME_CAR_STRIDE + 0x359) > 0) &&
            gc_rs8(IN_A_FREEZE_CTRL) == 0) {
            u32 gcar = IN_A_GAME_CAR + (u32)gc_rs16(car + IN_CAR_GCAR) * IN_GAME_CAR_STRIDE;
            int pick = 0;
            if (gc_r32(rec + IN_REC_REVERSE) & cur) {
                gc_w8(car + IN_CAR_GEAR, 0xFF);
            } else {
                u32 edge = gc_r32(IN_A_EDGE + port * 4u);
                if (gc_r32(rec + IN_REC_GEARDN) & edge) {
                    s8 g = (s8)(gc_rs8(car + IN_CAR_GEAR) - 1);
                    gc_w8(car + IN_CAR_GEAR, (u8)(g > 0 ? g : 1));
                } else if (gc_r32(rec + IN_REC_GEARUP) & edge) {
                    gc_w8(car + IN_CAR_GEAR, (u8)(gc_rs8(car + IN_CAR_GEAR) + 1));
                    if (!(gc_rs8(car + IN_CAR_GEAR) < 5)) gc_w8(car + IN_CAR_GEAR, 4);
                    if (gc_rs8(car + IN_CAR_GEAR) == 0) pick = 1;
                } else if (gc_rs8(car + IN_CAR_GEAR) < 0) {
                    pick = 1;                     /* reverse released: pick by speed */
                }
            }
            if (pick) {
                s32 v = gc_rs16(gcar + 0xF8) >> 2;
                u8 g = v >= 0x6F ? 4 : v >= 0x51 ? 3 : v >= 0x33 ? 2 : 1;
                gc_w8(car + IN_CAR_GEAR, g);
            }
        }
        u32 kind = gc_r32(IN_A_RACE_KIND);
        if (kind == 2 || gc_rs8(IN_A_FREEZE_CTRL) != 0) gc_w8(car + IN_CAR_731, 0);
        else gc_w8(car + IN_CAR_731, (gc_r32(rec + IN_REC_BTN731) & cur) ? 1 : 0);
        if (gc_r32(IN_A_RACE_KIND) == 6 || gc_rs8(IN_A_FREEZE_CTRL) != 0) gc_w8(car + IN_CAR_732, 0);
        else gc_w8(car + IN_CAR_732, (gc_r32(rec + IN_REC_BTN732) & gc_r32(IN_A_EDGE + port * 4u)) ? 1 : 0);
    }
}
