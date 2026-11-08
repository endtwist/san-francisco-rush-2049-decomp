/* countdown_handler @ 0x800FBC30 (496 B) — hand decompilation from the ROM
 * disassembly. Scrolling "waiting for player N" banner: finds the first
 * player slot not ready, formats the banner (sprintf, ROM libc) and scrolls it
 * leftwards from x = 320 (D_801146F8). -O3 IPA: s-registers clobbered;
 * slot_state_setup takes its argument in $s2. */
#include "types.h"

extern s32 sprintf(char *dst, const char *fmt, ...);
extern void func_800A4770(char *s, u32 a);
extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern s32 slot_state_setup(s32 n);           /* IPA $s2 */
extern void dispatch_handler(s32 a);
extern void state_utility(s32 x, s32 color, char *s);
extern u32 object_utility(char *s, s32 n);

extern s32 gTrackDataA;
extern s16 active_player_count;
extern s8 gPlayerStatusArray[];   /* 0x10 stride */
extern s32 D_801613B0;
extern s32 D_801146F8;
extern char D_80120308[], D_8012030C[];
extern u8 *countdown_object;
extern u8 gMainGameStruct[];
extern u32 state_word_a;

void countdown_handler(void)
{
    char num[8];
    char text[0x100];
    s32 n;
    s32 i;
    u8 *obj;
    u32 v;
    s32 x;
    s32 w;

    n = (gTrackDataA == 2) ? 1 : active_player_count;
    for (i = 0; i < n; i++) {
        if (gPlayerStatusArray[i * 0x10] == 0) {
            break;
        }
    }
    D_801613B0 = i;
    if (!(i < n)) {
        D_801146F8 = 0x140;
        return;
    }
    sprintf(num, D_80120308, i + 1);
    obj = countdown_object;
    sprintf(text, D_8012030C, *(u32 *)(obj + 0x1F0), num, *(u32 *)(obj + 0x1F4), num, *(u32 *)(obj + 0x1F8), n,
            *(u32 *)(obj + 0x1FC));
    func_800A4770(text, *(u32 *)(countdown_object + 0x200));
    osRecvMesg(gMainGameStruct, 0, 1);
    slot_state_setup(11);
    osJamMesg(gMainGameStruct, 0, 0);
    dispatch_handler(0x16);
    v = state_word_a;
    if (!(v & 1) && !(v & 2)) {
        if ((v & 0x40000000) || (v & 4) || (v & 8)) {
            state_utility((s16)D_801146F8, 8, text);
        } else {
            state_utility((s16)D_801146F8, 0xCD, text);
        }
    }
    x = D_801146F8;
    w = object_utility(text, -1);
    D_801146F8 = x - 1;
    if (x - 1 < -w) {
        D_801146F8 = 0x140;
    }
}
