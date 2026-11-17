/* car_lod_select @ 0x800A4508 (324 B) — hand fix of the codex_controller_all_entries_b131
 * group draft against the ROM disassembly (the name is historical: it is the
 * game-object/controller list init + audio thread start). Fixes: the flag at
 * 0x8011EAE0 (lui 0x8012 - 0x1520; the draft wrote 0x8012EAE0); func_800A3724
 * takes the port in $a3 (IPA map in game/tests/oracle_vehicle/argmaps.txt). */
#include "types.h"

extern void func_80091FBC(void *list, void *slot, void *head);
extern void func_800A3724(u32 port);          /* IPA $a3 */
extern void func_800A43FC(void);
extern void osCreateThread(void *t, s32 id, void *entry, void *arg, void *sp, s32 pri);
extern void osStartThread(void *t);
extern void audio_queue_process(void *);

extern s32 D_80144008;
extern u8 D_801460E0[];
extern u8 D_80144DC0[];
extern u8 D_801460C0[];
extern u8 *D_80144C60[];
extern u8 gObjectArrayStart[];
extern u8 player_slots[];
extern u8 D_800349F0[];
extern u8 D_800329F0[];
extern u8 D_8011EAE0;

void car_lod_select(s32 mode)
{
    u8 *list = D_801460E0;
    u8 *rec;
    u8 **slot;
    s32 port;

    D_80144008 = mode;
    list[0] = 1;
    list[1] = 1;
    *(s32 *)(list + 4) = 0;
    *(s32 *)(list + 12) = 0;
    *(s32 *)(list + 8) = 0;
    rec = D_80144DC0;
    slot = D_80144C60;
    do {
        *slot = rec;
        func_80091FBC(list, slot, *(void **)(list + 8));
        rec += 0x4C;
        slot++;
    } while (rec < D_801460C0);
    {
        u8 *l = gObjectArrayStart;
        u8 *c = player_slots;
        for (port = 0; port < 4; port++) {
            l[0] = 1;
            l[1] = 1;
            *(s32 *)(l + 8) = 0;
            *(s32 *)(l + 12) = 0;
            *(s32 *)(l + 4) = 0;
            c[5] = 0;
            func_800A3724((u8)port);
            l += 0x10;
            c += 0x304;
        }
    }
    osCreateThread(D_800349F0, 2, (void *)audio_queue_process, 0, D_800329F0, 6);
    osStartThread(D_800349F0);
    D_8011EAE0 = 1;
    func_800A43FC();
}
