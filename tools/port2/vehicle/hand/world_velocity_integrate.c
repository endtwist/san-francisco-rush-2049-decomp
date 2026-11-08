/* world_velocity_integrate @ 0x800ED804 (712 B) — hand decompilation from the
 * ROM disassembly (the inventory name is historical; every source was an
 * empty stub or an unrelated physics guess). It is a tiny bytecode
 * interpreter over the text/command buffer D_80149DD8[D_80149DD0] under the
 * gMainGameStruct message lock: 0 font(u8) [slot_state_setup, IPA $s2],
 * 1 mode_byte2_set(u8), 2 mode_byte_set(u8), 3 x,y (s16 BE pair, 0x8000 =
 * keep), 4 func_800ED66C(f32 BE), 5 colour r,g,b,a, 6 len + text
 * [audio_doppler_calc, IPA $s2 = text, $s0 = len]. */
#include "types.h"

extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern void func_800B6748(void *a, void *b, void *c, void *d, void *e, void *f, void *g); /* IPA a0-a3,t0-t2 */
extern s32 slot_state_setup(s32 n);           /* IPA $s2 */
extern void mode_byte2_set(s32 a);
extern void mode_byte_set(s32 a);
extern void func_800ED66C(f32 v);
extern void func_800B7360(u32 r, u32 g, u32 b, u32 a);
extern void audio_doppler_calc(u8 *text, s32 len);   /* IPA $s2, $s0 */

extern s8 D_8011474C;
extern s8 D_8011473C;
extern u8 gMainGameStruct[];
extern u8 D_80149B48[], D_80114748[], D_80149B60[], D_80149B70[];
extern s16 D_80149D92, D_80149D9E;
extern s8 D_80149DA0;
extern u32 D_80149B88;
extern s32 D_80149DD0;
extern u8 D_80149DD8[];

void world_velocity_integrate(s32 arg)
{
    s32 i, n;
    u8 *p;

    if (D_8011474C == 0)
        return;
    osRecvMesg(gMainGameStruct, 0, 1);
    D_8011473C = (s8)arg;
    func_800B6748(D_80149B48, D_80114748, &D_80149D92, &D_80149D9E, &D_80149DA0, D_80149B60, D_80149B70);
    slot_state_setup(D_80149DA0);
    D_80149B88 &= 0x8000;
    n = D_80149DD0;
    for (i = 0; i < n;) {
        u32 op = D_80149DD8[i];
        p = &D_80149DD8[i + 1];
        i++;
        if (op >= 7)
            continue;
        switch (op) {
        case 0:
            i++;
            slot_state_setup(p[0]);
            n = D_80149DD0;
            break;
        case 1:
            i++;
            mode_byte2_set(p[0]);
            n = D_80149DD0;
            break;
        case 2:
            i++;
            mode_byte_set(p[0]);
            n = D_80149DD0;
            break;
        case 3: {
            s16 x = (s16)((p[0] << 8) | p[1]);
            s16 y = (s16)((p[2] << 8) | p[3]);
            if (x != -0x8000) D_80149D92 = x;
            if (y != -0x8000) D_80149D9E = y;
            i += 4;
            break;
        }
        case 4: {
            u32 w;
            i += 4;
            w = ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
            func_800ED66C(*(f32 *)&w);
            n = D_80149DD0;
            break;
        }
        case 5:
            func_800B7360(p[0], p[1], p[2], p[3]);
            i += 4;
            n = D_80149DD0;
            break;
        case 6: {
            s32 len = p[0];
            i++;
            audio_doppler_calc(&D_80149DD8[i], len);
            n = D_80149DD0;
            i += len;
            break;
        }
        }
    }
    osJamMesg(gMainGameStruct, 0, 0);
}
