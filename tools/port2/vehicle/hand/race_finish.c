/* race_finish @ 0x80107AF4 (1000 B) — hand decompilation from the ROM
 * disassembly (no usable source: the only attempt is an empty stub). The name
 * is historical: it draws each racing player's "P/N" position readout (digit
 * per character with a drop shadow) in multi-player races. Returns 1.
 * slot_state_setup takes its argument in $s2 (IPA; wave-1 ipa map). */
#include "types.h"

extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern s32 slot_state_setup(s32 n);           /* IPA $s2 */
extern void render_helper(f32 v);
extern s32 camera_shake_update(s32 a);
extern s32 func_800CF604(s16 player);
extern void dispatch_handler(s32 a);
extern void state_utility(s32 x, s32 y, char *s);
extern void func_800B7360(u32 r, u32 g, u32 b, u32 a);

extern u32 state_word_a;
extern s16 D_801543CA;
extern s32 gTrackDataA;
extern s8 D_8016137C;
extern s32 D_80118E20, D_80118E24;
extern s16 D_80151AD0;
extern u8 gMainGameStruct[];
extern u8 gPlayerCarState1[];
extern s32 D_80115CA8[];
extern u8 D_80116168[];

static void font(s32 n)
{
    osRecvMesg(gMainGameStruct, 0, 1);
    slot_state_setup(n);
    osJamMesg(gMainGameStruct, 0, 0);
}

s32 race_finish(void)
{
    char b[8];
    s32 step, p, s6, y0, y1;
    char *c;
    u8 *car;
    s32 *pos;

    if ((state_word_a & 8) || D_801543CA < 2 || gTrackDataA == 1 || D_8016137C == 0)
        return 1;
    render_helper(0.0f);
    D_80118E24 = 3;
    D_80118E20 = 1;
    font(D_80151AD0 == 1 ? 8 : 5);
    step = camera_shake_update(0x38);
    b[5] = '/';
    b[6] = (char)(D_801543CA + '0');
    for (p = 0; p < D_80151AD0; p++) {
        if (func_800CF604((s16)p) == 0)
            continue;
        car = gPlayerCarState1 + p * 0x3B8;
        if (car[0xEF] == 1)
            continue;
        pos = (s32 *)((u8 *)D_80115CA8 + D_80151AD0 * 32 + p * 8);
        y0 = pos[-7];
        s6 = pos[-8] - step;
        b[4] = (char)(car[0xEE] + '1');
        y1 = (s16)(y0 + 1);
        y0 = (s16)y0;
        for (c = &b[4]; c != &b[7]; c++) {
            b[0] = *c;
            b[1] = 0;
            if (c < &b[6]) font(D_80151AD0 == 1 ? 8 : 5);
            else font(D_80151AD0 == 1 ? 5 : 6);
            dispatch_handler(0);
            state_utility((s16)(s6 + 1), y1, b);
            if (c == &b[4]) {
                u8 *col = D_80116168 + p * 4;
                func_800B7360(col[0], col[1], col[2], 0xFF);
            } else
                dispatch_handler(1);
            state_utility((s16)s6, y0, b);
            s6 += step;
        }
    }
    D_80118E24 = 3;
    D_80118E20 = 0;
    render_helper(-1.0f);
    return 1;
}
