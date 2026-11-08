/* drone_collision_avoid @ 0x800D6E7C (852 B) — hand decompilation from the ROM
 * disassembly (tools/port2/vehicle/mdis2.py). The inventory name is a guess:
 * the code lays out a 4-row text menu (string widths via object_utility,
 * upper-casing the 14 option labels of row 2) and writes the box geometry to
 * D_80110650[0..3]. -O3 IPA: s-registers are clobbered without saves (the
 * caller does not need them), no parameters. */
#include "types.h"

extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern s32 slot_state_setup(s32 n);   /* IPA: n in $s2 (tools/port/data/argmaps.txt) */
extern u32 object_utility(void *str, s32 n);
extern s32 object_helper(void);
extern void func_800BE6A4(u8 *dst, void *src);

extern u8 gMainGameStruct[];
extern u8 *D_8017A4E4;          /* countdown_state + 0x4 */
extern u8 *D_8017A4EC;          /* countdown_state + 0xC */
extern u8 **D_8017A4F0;         /* countdown_state + 0x10: string table */
extern u8 *D_80110030[];        /* 12 label strings */
extern u8 D_8011F6E8[];
extern u8 D_8011F6EC[];
extern s32 D_80110650[4];

void drone_collision_avoid(void)
{
    u8 buf[0x2C];
    u32 w0;
    u32 w1;
    u32 v;
    s32 row;
    s32 off;
    s32 count;
    s32 i;
    u8 *p;
    u8 c;

    osRecvMesg(gMainGameStruct, 0, 1);
    slot_state_setup(10);
    osJamMesg(gMainGameStruct, 0, 0);
    w0 = 0;
    count = 0;
    w1 = 0;
    row = 0;
    off = 0;
    do {
        v = object_utility(*(u8 **)((u8 *)D_8017A4F0 + *(u16 *)(D_8017A4EC + 0x4E) * 4 + off), -1);
        if (w0 < v) {
            w0 = object_utility(*(u8 **)((u8 *)D_8017A4F0 + *(u16 *)(D_8017A4EC + 0x4E) * 4 + off), -1);
        }
        if (row == 0 || row == 1) {
            v = object_utility(D_8011F6E8, -1);
            if (w1 < v) {
                w1 = object_utility(D_8011F6EC, -1);
            }
        } else if (row == 2) {
            for (i = 0; i != 14; i++) {
                if (i < 12) {
                    func_800BE6A4(buf, D_80110030[i]);
                } else if (i == 12) {
                    func_800BE6A4(buf, *(u8 **)(D_8017A4E4 + 0x88));
                } else if (i == 13) {
                    func_800BE6A4(buf, D_8017A4F0[*(u16 *)(D_8017A4EC + 0x20)]);
                }
                for (p = buf; (c = *p) != 0; p++) {
                    if (c >= 0x61 && c < 0x7B) {
                        *p = c ^ 0x20;
                    } else {
                        *p = c;
                    }
                }
                v = object_utility(buf, -1);
                if (w1 < v) {
                    w1 = object_utility(buf, -1);
                }
            }
        } else if (row == 3) {
            v = object_utility(D_8017A4F0[*(u16 *)(D_8017A4EC + 0x50)], -1);
            if (w1 < v) {
                w1 = object_utility(D_8017A4F0[*(u16 *)(D_8017A4EC + 0x50)], -1);
            }
            v = object_utility(D_8017A4F0[*(u16 *)(D_8017A4EC + 0x50) + 1], -1);
            if (w1 < v) {
                w1 = object_utility(D_8017A4F0[*(u16 *)(D_8017A4EC + 0x50) + 1], -1);
            }
        }
        count++;
        off += 4;
        row++;
    } while (row != 4);
    D_80110650[1] = w0 + w1 + 10;
    D_80110650[2] = (u32)object_helper() * count;
    D_80110650[0] = 160 - D_80110650[1] / 2;
    D_80110650[3] = D_80110650[0] + w0 + 5;
}
