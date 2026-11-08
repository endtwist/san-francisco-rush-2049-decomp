/* camera_victory @ 0x800C6404 (1468 B) — hand decompilation from the ROM
 * disassembly. The inventory name is a guess; src/car_pipeline.c calls it the
 * "wheel pre-pass" of car physics phase A (0x800CF06C): for each wheel,
 * floor() its x/z contact into a grid cell, collect the distinct collision
 * cells (handbrake_apply = cell lookup), walk the cells' face lists
 * (camera_play_script per new face), then per flagged face test each wheel
 * (func_800C3AD0, IPA s4,s2,s6,s0,fp,s5,s7,f20) and record a contact
 * (func_800C36A0, IPA s1,s2); finally copy the 12 contact floats
 * car+0x274.. to car+0x2A4.. */
#include "types.h"

typedef struct {
    u8 *face;          /* 0x00 (sp+0xCC) */
    f32 buf[9];        /* 0x04 (sp+0xD0) */
    s16 w0;            /* 0x28 (sp+0xF4) */
    s16 w1;            /* 0x2A (sp+0xF6) */
    f32 depth;         /* 0x2C (sp+0xF8) */
} Tmpl;                /* 0x30 */

extern Tmpl D_801174DC;
extern s8 D_801174C4[4];
extern u8 *D_80152460;
extern u8 *D_801497F8;

extern u8 *handbrake_apply(u32 n, s16 x, s16 y, s16 *out);
extern void func_800ADCE0(u8 *input, s32 count, u16 *front, s32 marker);
extern void camera_play_script(u8 *car, u8 *face, Tmpl *t);
extern void func_800C36A0(u8 *car, Tmpl *t);                       /* IPA s1,s2 */
extern s16 func_800C3AD0(u8 *poly, f32 *wp, f32 *q, f32 *pt, f32 *bound, u16 *outIdx,
                         f32 *mat, f32 zmin);                        /* IPA s4,s2,s6,s0,fp,s5,s7,f20 */
extern void steering_sensitivity(u8 *face, u16 idx, f32 *pos, f32 *out, f32 *mat, f32 thr);
extern void func_800A61B0(f32 *a, f32 *b, f32 *c);

static f32 vfloor(f32 f)
{
    if (f < 0.0f && (f32)(s32)f != f) {
        return f - 1.0f;
    }
    return f;
}

void camera_victory(u8 *car)
{
    Tmpl t;
    s16 cellIdx;
    u16 faces[142];    /* sp+0x114 .. sp+0x230 */
    s16 cellS[4];
    u8 *cellP[4];
    f32 vec[3];
    f32 tmp[3];
    f32 bound;
    u16 hit;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 cnt;
    s32 end;
    s32 dup;
    s32 t0;
    u8 *cell;
    u8 *face;
    u8 *src;
    s32 w;
    u8 *wv;
    f32 x;
    f32 z;

    t = D_801174DC;
    n = 0;
    for (i = 0; i < 4; i++) {
        x = vfloor(*(f32 *)(car + i * 0xC + 0x274));
        z = vfloor(*(f32 *)(car + i * 0xC + 0x27C));
        cell = handbrake_apply(*(u32 *)(car + i * 4 + 0x3A0), (s16)(s32)x, (s16)(s32)z, &cellIdx);
        if (cell != 0) {
            dup = 1;
            for (j = n - 1; j >= 0; j--) {
                if (cell == cellP[j] && cellIdx == cellS[j]) {
                    dup = 0;
                    break;
                }
            }
            if (dup) {
                cellS[n] = cellIdx;
                cellP[n] = cell;
                n++;
            }
        }
    }
    cnt = 0;
    for (k = 0; k < n; k++) {
        cell = cellP[k];
        t0 = *(u16 *)(cell + 0xC + cellS[k] * 2);
        if ((0x10 << cellS[k]) & cell[3]) {
            t0 |= 0x10000;
        }
        if (t0 != 0) {
            src = D_80152460 + t0;
            end = *src;
            func_800ADCE0(src + 1, end, &faces[cnt], 0);
            end += cnt;
            for (j = cnt; j < end; j++) {
                face = D_801497F8 + faces[j] * 0x18;
                if (t.face != face) {
                    if (!(*(u16 *)face & 0x4000) && !(*(u16 *)face & 0x2000) && (*(u16 *)face & 0xF) != 0xF) {
                        camera_play_script(car, face, &t);
                        *(u16 *)face |= 0x4000;
                    }
                }
            }
            cnt = end;
        }
    }
    if (t.face != 0) {
        func_800C36A0(car, &t);
    }
    for (k = 0; k < cnt; k++) {
        face = D_801497F8 + faces[k] * 0x18;
        *(u16 *)face &= 0xBFFF;
        if (*(u16 *)face & 0x2000) {
            for (j = 0; j != 4; j++) {
                w = D_801174C4[j];
                wv = car + w * 0xC;
                bound = 250.0f;
                if (func_800C3AD0(face, (f32 *)(wv + 0x274), (f32 *)(wv + 0x2A4), vec, &bound, &hit, t.buf, -5.0f) != 0) {
                    steering_sensitivity(face, hit, (f32 *)(car + j * 0xC + 0x274), vec, t.buf, 0.0f);
                    bound = vec[1];
                    if (!(vec[1] < -5.0f) && !(0.0f <= vec[1])) {
                        w = D_801174C4[j];
                        wv = car + w * 0xC;
                        vec[0] = *(f32 *)(wv + 0x274) - *(f32 *)(wv + 0x2A4);
                        vec[1] = *(f32 *)(wv + 0x278) - *(f32 *)(wv + 0x2A8);
                        vec[2] = *(f32 *)(wv + 0x27C) - *(f32 *)(wv + 0x2AC);
                        func_800A61B0(vec, tmp, t.buf);
                        if (!(0.0f <= tmp[1])) {
                            t.face = face;
                            t.w0 = j;
                            t.w1 = j;
                            t.depth = -bound;
                            func_800C36A0(car, &t);
                        }
                    }
                }
            }
        }
    }
    for (i = 0; i < 12; i++) {
        *(f32 *)(car + 0x2A4 + i * 4) = *(f32 *)(car + 0x274 + i * 4);
    }
}
