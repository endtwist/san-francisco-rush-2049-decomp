/* drone_ai_update @ 0x80093B20 (3280 B) — hand decompilation from the ROM
 * disassembly (replaces the cloud/bigfish m2c seed, which read several
 * pointer/u16 tables as bytes and called matrix_scale_apply / entity_tick_main
 * without their IPA arguments). Per-car model/light/palette updater: averages
 * the four palette colours of the car (blended towards the track's fade colour
 * by distance), fades the light alpha (car+0x360), writes the model-slot colours
 * and visibility, and picks the light model state.
 * IPA callees: entity_tick_main (idx $s5, hidden $a0), matrix_scale_apply
 * (v $t0, show $s0, part $a3). */
#include "types.h"

extern void model_data_load(s32 a, s32 mode, u32 v);
extern void model_transform_setup(s32 a, s32 mode, u32 v);
extern void entity_tick_main(s16 idx, s32 hidden);                 /* IPA s5,a0 */
extern void func_80092FE0(s16 idx, u32 *val);
extern u16 func_80092B80(s16 idx, u8 mode);
extern s32 matrix_scale_apply(void *v, s32 show, s32 part);        /* IPA t0,s0,a3 */
extern u16 string_copy_format(void *a, s32 b, s32 c, s32 d);

extern u8 D_8012E700[];          /* model slots, 0x44 stride: +0 flags, +0x14 tex, +0x3C/+0x40 colours */
extern u8 gPlayerCarState1[];    /* 0x3B8 stride */
extern u8 D_80139320[];          /* per-car model ids, 0x40 stride */
extern u8 gTrackDataB[];         /* 0x808 stride */
extern s8 D_8014978C;            /* track */
extern u8 *D_8011AF90[];         /* palette per track */
extern s32 D_8011B468[];         /* fade colour index per track */
extern f32 D_80123A60;
extern u32 D_8011ADC0[];         /* two colours per track */
extern s32 gTrackDataA;
extern u32 state_word_a;
extern s8 D_8013FECD;
extern u8 D_801234A4[];
extern u8 D_80140BDC;
extern u16 D_80142998;
extern s16 D_80151AD0;
extern s8 D_8013F1D8;
extern s8 D_80140418;
extern u16 D_801427C0[];

void drone_ai_update(u8 *ent, s16 alive)
{
    u32 colA;            /* sp+0x160 */
    u32 colB;            /* sp+0x15C */
    u32 col;             /* sp+0x164 */
    u32 fade;            /* sp+0x12C */
    u8 avg[4];           /* sp+0x128 */
    u8 *c;
    u8 *mdl;
    u8 *st;
    u8 *pal;
    u8 *p0, *p1, *p2, *p3;
    u8 *slotp;
    u8 *t0p;
    s16 slot;
    s16 car;
    u32 tex0;
    s32 hidden;
    s32 m14;
    s32 m10;
    s32 v1;
    s32 id;
    s32 a3;
    u32 v0;
    u16 t;
    f32 f0;
    f32 f2;
    f32 g;

    slot = *(s16 *)(ent + 6);
    car = *(s16 *)(ent + 8);
    tex0 = *(u16 *)(D_8012E700 + slot * 0x44 + 0x14);
    if (alive == 0) {
        if (slot >= 0) {
            model_data_load(slot, 1, 0xF);
        }
        *(s32 *)(ent + 0x14) = 0;
        *(s16 *)(ent + 6) = -1;
        return;
    }
    c = gPlayerCarState1 + car * 0x3B8;
    hidden = (*(u32 *)(c + 0xE8) & 0x10) != 0;
    mdl = D_80139320 + car * 0x40;
    m14 = *(s32 *)(mdl + 0x14);
    m10 = *(s32 *)(mdl + 0x10);
    st = gTrackDataB + car * 0x808;
    if (st[8] == 2) {
        entity_tick_main(car, hidden);
    }
    pal = D_8011AF90[D_8014978C];
    p0 = pal + ((*(u16 *)(c + 0x344) & 0xF800) >> 11) * 4;
    p3 = pal + ((*(u16 *)(c + 0x34A) & 0xF800) >> 11) * 4;
    p1 = pal + ((*(u16 *)(c + 0x346) & 0xF800) >> 11) * 4;
    p2 = pal + ((*(u16 *)(c + 0x348) & 0xF800) >> 11) * 4;
    avg[0] = (u32)(p3[0] + p0[0] + p1[0] + p2[0]) >> 2;
    avg[1] = (u32)(p3[1] + p0[1] + p1[1] + p2[1]) >> 2;
    avg[2] = (u32)(p3[2] + p0[2] + p1[2] + p2[2]) >> 2;
    f0 = *(f32 *)(st + 0x5F4);
    if (20.0f <= f0) {
        f2 = (f0 - 20.0f) * D_80123A60;
        if (1.0f < f2) {
            col = *(u32 *)(pal + D_8011B468[D_8014978C] * 4);
            goto have_col;
        }
        if (0.0f < f2) {
            fade = *(u32 *)(pal + D_8011B468[D_8014978C] * 4);
            g = 1.0f - f2;
            avg[0] = (u32)((f32)avg[0] * g + (f32)((u8 *)&fade)[0] * f2);
            avg[1] = (u32)((f32)avg[1] * g + (f32)((u8 *)&fade)[1] * f2);
            avg[2] = (u32)((f32)avg[2] * g + (f32)((u8 *)&fade)[2] * f2);
        }
    }
    avg[3] = 0xFF;
    col = *(u32 *)avg;
have_col:
    *(u32 *)(c + 0x350) = *(u32 *)(c + 0x34C);
    *(u32 *)(c + 0x34C) = col;
    colA = D_8011ADC0[D_8014978C * 2];
    colB = D_8011ADC0[D_8014978C * 2 + 1];
    if (*(s8 *)(c + 0x35A) != 0) {
        if (*(u32 *)(c + 0x360) < 0x20) {
            *(u32 *)(c + 0x360) = 0;
        } else {
            *(u32 *)(c + 0x360) = *(u32 *)(c + 0x360) - 0x19;
        }
    } else {
        if (*(u32 *)(c + 0x360) < 0xE1) {
            *(u32 *)(c + 0x360) = *(u32 *)(c + 0x360) + 0x19;
        } else {
            *(u32 *)(c + 0x360) = 0xFF;
        }
    }
    ((u8 *)&colA)[3] = *(u32 *)(c + 0x360);
    ((u8 *)&colB)[3] = *(u32 *)(c + 0x360);
    if (gTrackDataA == 2 && car > 0) {
        ((u8 *)&col)[3] = 0x80;
    } else if (gTrackDataA == 6 && (*(u32 *)(c + 0x38C) & 1)) {
        ((u8 *)&col)[3] = c[0x3A1];
        ((u8 *)&colA)[3] = c[0x3A1];
        ((u8 *)&colB)[3] = c[0x3A1];
    } else {
        ((u8 *)&col)[3] = 0xFF;
    }
    func_80092FE0(car, &col);
    id = *(s32 *)(mdl + 0x14);
    *(u32 *)(D_8012E700 + (s16)id * 0x44 + 0x3C) = colA;
    *(u32 *)(D_8012E700 + (s16)id * 0x44 + 0x40) = colB;
    if (hidden) {
        c[0x35F] = 0;
        if (func_80092B80(car, 0xD) != tex0) {
            t = func_80092B80(car, 0xD);
            *(u16 *)(D_8012E700 + *(s16 *)(ent + 6) * 0x44 + 0x14) = t;
        }
        model_data_load(m10, 1, 0xF);
        model_data_load(m14, 1, 0xF);
        matrix_scale_apply(ent, 1, *(s8 *)(c + 0x35C));
        return;
    }
    v1 = state_word_a & 0x100;
    if (v1 != 0 && D_8013FECD != 0 && *(s8 *)(c + 0x35F) == 0) {
        D_80142998 = string_copy_format(D_801234A4, 0, (s8)(D_80140BDC - 1), 0);
        c[0x35F] = 1;
        v1 = state_word_a & 0x100;
    }
    if (v1 != 0 && D_8013FECD == 0 && *(s8 *)(c + 0x35F) != 0) {
        c[0x35F] = 0;
    }
    if (*(s8 *)(c + 0x35F) != 0) {
        if (tex0 != D_80142998) {
            *(u16 *)(D_8012E700 + *(s16 *)(ent + 6) * 0x44 + 0x14) = D_80142998;
        }
        model_data_load(m10, 1, 0xF);
        model_data_load(m14, 1, 0xF);
        matrix_scale_apply(ent, *(s8 *)(c + 0x35D) >= 2, *(s8 *)(c + 0x35C));
        return;
    }
    if (state_word_a & 0x100) {
        return;
    }
    matrix_scale_apply(ent, *(s8 *)(c + 0x35D) >= 2, *(s8 *)(c + 0x35C));
    if (*(s8 *)(c + 0x35A) != 0) {
        if (*(u32 *)(c + 0x360) < 0x11) {
            model_data_load(m14, 1, 0xF);
        } else {
            id = *(s32 *)(mdl + 0x14);
            ((u8 *)&colA)[3] = *(u32 *)(c + 0x360);
            ((u8 *)&colB)[3] = *(u32 *)(c + 0x360);
            *(u32 *)(D_8012E700 + (s16)id * 0x44 + 0x3C) = colA;
            *(u32 *)(D_8012E700 + (s16)id * 0x44 + 0x40) = colB;
        }
    } else if ((gTrackDataA == 6 || gTrackDataA == 4) && D_80151AD0 >= 3) {
        model_data_load(m14, 1, 0xF);
    } else if ((state_word_a & 0x7C0000) && D_8013F1D8 != 0) {
        model_data_load(m14, 1, 0xF);
    } else {
        a3 = *(s8 *)(c + 0x35C);
        if (a3 < 0 || *(s8 *)(c + 0x35D) >= 2) {
            model_transform_setup(m14, 0, 0xF);
        } else {
            model_data_load(m14, 1, 1 << a3);
        }
    }
    if (func_80092B80(car, st[8]) != tex0) {
        t = func_80092B80(car, st[8]);
        *(u16 *)(D_8012E700 + *(s16 *)(ent + 6) * 0x44 + 0x14) = t;
    }
    slotp = D_8012E700 + *(s16 *)(ent + 6) * 0x44;
    if (gTrackDataA == 6 && *(s16 *)(st + 0x6C4) >= 0) {
        *(u32 *)(D_8012E700 + *(s16 *)(ent + 6) * 0x44) |= 0x80000000;
    } else if (D_80140418 != 0 || (*(u32 *)(c + 0xE8) & 8)) {
        *(u32 *)(D_8012E700 + *(s16 *)(ent + 6) * 0x44) ^= 0x80000000;
    } else {
        *(u32 *)(D_8012E700 + *(s16 *)(ent + 6) * 0x44) &= 0x7FFFFFFF;
    }
    if (*(s8 *)(c + 0x35D) != 1 || D_80151AD0 >= 2) {
        model_data_load(m10, 1, 0xF);
        return;
    }
    slotp = D_8012E700 + (s16)m10 * 0x44;
    t0p = D_8012E700 + (u32)m10 * 0x44;
    t = D_801427C0[(s16)(car * 3 + 1)];
    a3 = *(s8 *)(c + 0x35C);
    v0 = *(u32 *)slotp;
    if (*(u16 *)(t0p + 0x14) != t) {
        *(u16 *)(slotp + 0x14) = t;
        a3 = *(s8 *)(c + 0x35C);
    }
    if ((0x100 << a3) & v0) {
        model_transform_setup(m10, 0, 1 << a3);
    }
    if (D_80140418 != 0 || (*(u32 *)(c + 0xE8) & 8)) {
        *(u32 *)t0p ^= 0x80000000;
    } else {
        *(u32 *)t0p &= 0x7FFFFFFF;
    }
}
