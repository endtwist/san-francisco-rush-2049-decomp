/* AdjustSpeed @ 0x800A2680 (784 B) — hand decompilation from the ROM disassembly
 * (batch 15 lane G). The name is historical (arcade maxpath.c): the ROM body is the
 * controller-pak DELETE-FILE request handler. The w2d attempt (cloud/work/frontier/w2d/
 * AdjustSpeed/best.c) has the right shape but calls the lock / unlock helpers out of line
 * and passes no first argument to the heap free; this version follows the ROM:
 *   lock()   = (inline) first use creates the pak mutex queue 0x801497D0 (1 slot, buffer
 *              0x801527E4) and jams one message; then osRecvMesg(blocking) into a stack local
 *   unlock() = (inline) osJamMesg(0x801497D0, 0, NOBLOCK)
 * node->req: +0 next node, +8 done callback, +0x10 port, +0x11 file index, +0x48 buffer.
 * player_slots + port * 0x304: +0xC OSPfs, +0x74 error, +0x78 free bytes, +0x8C + 0x28 * index
 * the file record (+0 size, +4 game code, +8 company code, +0xA ext name, +0xE game name).
 * The heap free 0x80095FD8 is an IPA callee: buffer in $a1, flag in $a2 (its first instruction
 * overwrites $a0 with $a1; the ROM leaves a stale $a0); C signature (buffer, flag) per ipa_maps
 * (the flag is read by its callee 0x80095EF4).
 * symbol names follow symbol_addrs (0x8000A700 "osPfsRename" is libultra's osPfsDeleteFile
 * by its arguments; 0x800075E0 "osJamMesg"). */
#include "types.h"

extern s8 gSyncInitFlag;
extern u8 D_801497D0[];
extern u8 D_801527E4[];
extern s8 D_8011EAE8;
extern u8 player_slots[];
extern u8 gObjectArrayStart[];
extern void (*D_80144008)(s32 port, s32 error, s32 a2, s32 a3, s8 *retry, s8 *status, void (*cb)(void));
extern u8 gPlayerCarState2[];
extern u8 D_801460E0[];
extern void func_8008A6A4(void);
extern void osCreateMesgQueue(void *mq, void *buf, s32 count);
extern s32 osJamMesg(void *mq, void *msg, s32 flag);
extern s32 osRecvMesg(void *mq, void *msg, s32 flag);
extern s32 osPfsRename(void *pfs, u16 company, u32 game, u8 *name, u8 *ext);
extern s32 osPfsFreeBlocks(void *pfs, s32 *bytes);
extern s32 func_800A1E94(s32 err);
extern void audio_reverb_update(u32 buffer, s32 flag);   /* IPA: buffer in a1, flag in a2 (ipa_maps 80095FD8 a1,a2) */
extern void func_8009211C(void *list, void *node);
extern void func_80091FBC(void *list, void *node, void *head);

void AdjustSpeed(u8 *node)
{
    u8 *req;
    u8 *file;
    u8 *ctl;
    u8 *cur;
    u32 port;
    u32 buf;
    void (*done)(u8 *);
    s32 msg1;
    s32 msg2;
    s8 retry;
    s8 status;

    if (gSyncInitFlag == 0) {
        gSyncInitFlag = 1;
        osCreateMesgQueue(D_801497D0, D_801527E4, 1);
        osJamMesg(D_801497D0, 0, 0);
    }
    osRecvMesg(D_801497D0, &msg1, 1);
    req = *(u8 **)node;
    port = req[0x10];
    file = player_slots + port * 0x304 + req[0x11] * 0x28 + 0x8C;
    ctl = player_slots + port * 0x304;
    for (;;) {
        s32 result = osPfsRename(ctl + 0xC, *(u16 *)(file + 8), *(u32 *)(file + 4), file + 0xE, file + 0xA);
        if (result == 0) {
            break;
        }
        *(s32 *)(ctl + 0x74) = func_800A1E94(result);
        osJamMesg(D_801497D0, 0, 0);
        D_8011EAE8 = port;
        D_80144008(port, *(s32 *)(ctl + 0x74), 0, 0, &retry, &status, func_8008A6A4);
        D_8011EAE8 = -1;
        cur = *(u8 **)(gObjectArrayStart + port * 16 + 8);
        while (cur != 0) {
            if (node == cur) {
                break;
            }
            cur = **(u8 ***)cur;
        }
        if (cur == 0) {
            return;
        }
        if (gSyncInitFlag == 0) {
            gSyncInitFlag = 1;
            osCreateMesgQueue(D_801497D0, D_801527E4, 1);
            osJamMesg(D_801497D0, 0, 0);
        }
        osRecvMesg(D_801497D0, &msg2, 1);
        if (retry == 0) {
            osJamMesg(D_801497D0, 0, 0);
            return;
        }
    }
    osPfsFreeBlocks(ctl + 0xC, (s32 *)(ctl + 0x78));
    done = *(void (**)(u8 *))(req + 8);
    if (done != 0) {
        done(node);
    }
    *(u32 *)file = 0;
    buf = *(u32 *)(req + 0x48);
    if (buf != 0) {
        osRecvMesg(gPlayerCarState2, 0, 1);
        audio_reverb_update(buf, 0);
        osJamMesg(gPlayerCarState2, 0, 0);
        *(u32 *)(req + 0x48) = 0;
    }
    func_8009211C(gObjectArrayStart + (*(u8 **)node)[0x10] * 16, node);
    func_80091FBC(D_801460E0, node, *(u8 **)(D_801460E0 + 8));
    osJamMesg(D_801497D0, 0, 0);
}
