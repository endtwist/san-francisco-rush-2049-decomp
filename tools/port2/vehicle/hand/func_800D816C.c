/* func_800D816C @ 0x800D816C (2796 B) — hand decompilation from the ROM
 * disassembly (no C source existed anywhere). Per-player pause/selection
 * carousel: 12 item records of 0x40 bytes at D_80111998 + p*0x440 (item 8 is
 * hidden), slides the item column (+0x34) and the cursor (+0x3B4) towards
 * their targets at a clamped speed (D_80154648 / D_80154FC0, 180..540 /s),
 * spins the selected item (+0x8 angle, 4*pi /s), fades items out at the
 * column edges (+0x3C alpha into the 0x44-byte draw records at D_8012E700),
 * and loads/hides their models. -O3 IPA: the player index arrives in $t2
 * (argmaps.txt) and no s/f callee-saved register is preserved. */
#include "types.h"

extern void func_8008B32C(void *a, void *b, f32 c);
extern void func_800B5940(f32 a, void *b);
extern void func_800B5898(f32 a, void *b);
extern void *func_800B24EC(void *a, void *b, s32 c, s32 d, s32 e);
extern void func_8008D870(s32 a, void *b, s32 c);
extern void model_data_load(s32 a, s32 b, s32 c);
extern void model_transform_setup(s32 a, s32 b, s32 c);

extern s32 D_80154618[];
extern s32 D_80154630[];
extern f32 D_80154648[];
extern f32 D_80154FC0[];
extern u32 D_801140F0;
extern s16 D_8014A0F8[];
extern u8 D_80111998[];
extern f32 D_80112A9C, D_80112AA0, D_80112AA4, D_80112AA8, D_80112AAC, D_80112AB0, D_80112AB4;
extern f32 D_801241E8, D_801241EC, D_801241F0, D_801241F4, D_801241F8;
extern f32 __osScDeltaTime;
extern u8 D_8011418C[];
extern u8 D_80120270[], D_80120280[];
extern u8 D_80140BDC;
extern u8 D_8012E700[];

#define F(b, o) (*(f32 *)((b) + (o)))

static f32 absf(f32 x)
{
    if (x < 0.0f) x = -x;
    if (x == 0.0f) x = 0.0f;
    return x;
}

/* IDO float -> unsigned (trunc, overflow -> 0x80000000 | ..., negative -> ~0) */
static u32 f2u(f32 x)
{
    s32 t;
    if (!(x == x)) return 0xFFFFFFFFu;
    if (x >= 2147483648.0f) {
        x = x - 2147483648.0f;
        if (x >= 2147483648.0f) return 0xFFFFFFFFu;
        return (u32)(s32)x | 0x80000000u;
    }
    if (x < -2147483648.0f) return 0xFFFFFFFFu;
    t = (s32)x;
    if (t < 0) return 0xFFFFFFFFu;
    return (u32)t;
}

/* clamp a slide speed to [180, 540] (ROM: two stores per bound) */
static void clamp_speed(f32 *v, f32 one)
{
    f32 hi = 540.0f * one, lo = 180.0f * one;
    if (!(*v < hi)) *v = hi;
    if (!(lo < *v)) *v = lo;
}

void func_800D816C(s32 arg)
{
    s32 p = (s8)arg;
    s16 *sel;
    s32 *inst;
    s32 n, below, i, s3, off;
    u32 color;
    u8 flag;
    u8 *base, *s1, *s4;
    f32 f2, f14, f0, f12, f18, f26, f24, f22, f20, f16, sp, cur;
    f32 *v0;

    if (D_80154618[p] == 0)
        return;
    color = D_801140F0;
    flag = 1;
    sel = &D_8014A0F8[p];
    n = 0;
    below = 0;
    for (i = 0; i < 12; i++) {
        if (i == 8) continue;
        n++;
        if (i < *sel) below++;
    }
    f2 = (f32)(n - 1);
    f14 = D_80112AA8;
    f12 = D_80112AA0;
    f18 = D_80112A9C;
    f0 = f14 - D_80112AAC;
    base = D_80111998 + p * 0x440;
    f24 = (f32)below;
    if (f0 < f2 * f12 * f18)
        f26 = f14 - f24 * f0 / f2;
    else
        f26 = f14 - f24 * f12 * f18;
    cur = F(base, 0x3B4);                       /* memcpy(L, base + 0x3B0, 12): L[1] */

    F(base, 0x388) = F(base, 0x388) + D_801241E8 * __osScDeltaTime;
    if (D_801241E8 < F(base, 0x388))
        F(base, 0x388) = F(base, 0x388) - D_801241E8;
    f0 = D_80112AB4;
    f2 = D_80112AB0;
    f18 = D_80112A9C;
    F(base, 0x3B8) = f0;
    F(base, 0x3B0) = D_80112AA4 * f0 / f2 + -110.0f * f18;
    F(base, 0x3B4) = f26 * f0 / f2;
    inst = &D_80154630[p];
    if (*inst == 0) {
        f20 = cur;
        f16 = F(base, 0x3B4);
        f12 = absf(f16 - f20);
        v0 = &D_80154648[p];
        sp = *v0;
        if (sp < f12 * 60.0f * f18 / 10.0f) {
            *v0 = f12 * 60.0f * f18 / 10.0f;
            clamp_speed(v0, f18);
            sp = *v0;
        }
        if (f20 + sp * __osScDeltaTime < f16)
            F(base, 0x3B4) = f20 + sp * __osScDeltaTime;
        else if (f16 < f20 - sp * __osScDeltaTime)
            F(base, 0x3B4) = f20 - sp * __osScDeltaTime;
        else
            *v0 = 180.0f * f18;
    }
    func_8008B32C(D_8011418C, base + 0x38C, f18 * D_801241EC);
    func_800B5940(F(base, 0x388), base + 0x38C);
    func_800B5898(D_801241F0, base + 0x38C);

    f22 = f24 * D_80112AA0 * D_80112A9C + f26;
    f26 = 0.0f;
    s1 = base;
    off = 0;
    for (s3 = 0; s3 < 12; s3++, s1 += 0x40, off += 0x40) {
        s32 vis = 1, load = 1;
        f32 a = F(s1, 8);
        if (s3 == *sel) {
            if (a < D_801241F8) {
                F(s1, 8) = a + D_801241F4 * __osScDeltaTime;
                a = F(s1, 8);
            }
            if (D_801241F8 < a) F(s1, 8) = D_801241F8;
            if (*inst != 0) F(s1, 8) = D_801241F8;
        } else {
            if (f26 < a) {
                F(s1, 8) = a - D_801241F4 * __osScDeltaTime;
                a = F(s1, 8);
            }
            if (a < f26) F(s1, 8) = f26;
            if (*inst != 0) F(s1, 8) = f26;
        }
        cur = F(s1, 0x34);                      /* memcpy(L, s1 + 0x30, 12): L[1] */
        f18 = D_80112A9C;
        F(s1, 0x34) = f22;
        F(s1, 0x30) = -40.0f * f18 + D_80112AA4;
        F(s1, 0x38) = D_80112AB0;
        if (s3 == 10)
            F(s1, 0x30) = F(s1, 0x30) - 20.0f * f18;
        else if (s3 == 11)
            F(s1, 0x30) = F(s1, 0x30) + 20.0f * f18;
        if (*inst == 0) {
            f20 = cur;
            f12 = F(s1, 0x34);
            f16 = absf(f12 - f20);
            v0 = &D_80154FC0[p];
            sp = *v0;
            if (sp < f16 * 60.0f / 10.0f) {
                *v0 = f16 * 60.0f / 10.0f;
                clamp_speed(v0, f18);
                sp = *v0;
            }
            if (f20 + sp * __osScDeltaTime < f12) {
                flag = 0;
                F(s1, 0x34) = f20 + sp * __osScDeltaTime;
            } else if (f12 < f20 - sp * __osScDeltaTime) {
                flag = 0;
                F(s1, 0x34) = f20 - sp * __osScDeltaTime;
            }
        }
        func_8008B32C(D_8011418C, s1 + 0xC, f18);
        func_800B5898(F(s1, 8) - D_801241F0, s1 + 0xC);
        {
            u8 buf[0x16];
            if (D_801241F0 < F(s1, 8))
                s4 = func_800B24EC(D_80120270, buf, 0, (s8)(D_80140BDC - 1), 1);
            else
                s4 = func_800B24EC(D_80120280, buf, 0, (s8)(D_80140BDC - 1), 1);
        }
        func_8008D870(*(s16 *)(s1 + 6), s4, -1);
        f14 = D_80112AA8;
        f18 = D_80112A9C;
        f12 = F(s1, 0x34);
        f2 = D_80112AA0 * f18;
        if (f14 + f2 < f12) {
            s1[0x3C] = 0;
        } else {
            f0 = D_80112AAC;
            if (f12 < f0 - f2)
                s1[0x3C] = 0;
            else if (f14 < f12)
                s1[0x3C] = (u8)f2u(255.0f - (f12 - f14) * 255.0f / f2);
            else if (f12 < f0)
                s1[0x3C] = (u8)f2u(255.0f - (f0 - f12) * 255.0f / f2);
            else
                s1[0x3C] = 0xFF;
        }
        if (s3 == 8) vis = 0;
        if (vis == 0) s1[0x3C] = 0;
        color = (color & ~0xFFu) | s1[0x3C];
        *(u32 *)(D_8012E700 + 0x3C + (s16)*(s32 *)(s1 + 4) * 0x44) = color;
        if (s3 == 10) {
            u8 *it = base + off;
            F(base, 0x330) = F(it, 0x30);
            F(base, 0x334) = F(it, 0x34);
            F(base, 0x338) = F(it, 0x38);
            F(base, 0x330) = F(base, 0x330) + 180.0f * f18;
            func_8008B32C(D_8011418C, base + 0x30C, f18);
            func_800B5898(F(it, 8) - D_801241F0, base + 0x30C);
            func_8008D870(*(s16 *)(base + 0x306), s4, -1);
            *(u32 *)(D_8012E700 + 0x3C + *(s16 *)(base + 0x306) * 0x44) = color;
        }
        if (s3 == 8) load = 0;
        if (load == 0) {
            model_data_load(*(s32 *)(s1 + 4), 1, 15);
            if (s3 == 10) model_data_load(*(s32 *)(base + 0x304), 1, 15);
        } else if (s1[0x3C] == 0) {
            model_data_load(*(s32 *)(s1 + 4), 1, 15);
            if (s3 == 10) model_data_load(*(s32 *)(base + 0x304), 1, 15);
            f22 = f22 - D_80112AA0 * D_80112A9C;
        } else {
            s32 mask = 1 << p;
            model_transform_setup(*(s32 *)(s1 + 4), 0, mask);
            if (s3 == 10) model_transform_setup(*(s32 *)(base + 0x304), 0, mask);
            f22 = f22 - D_80112AA0 * D_80112A9C;
        }
    }
    if (flag == 1)
        D_80154FC0[p] = f26;
    *inst = 0;
}
