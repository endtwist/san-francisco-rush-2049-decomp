/* drone_set_catchup @ 0x800A2990 (852 B) — hand decompilation from the ROM disassembly
 * (batch 15 lane G). The name is historical: the ROM body is the controller-pak READ-FILE
 * request handler (references/stunt-mode-and-ghosts.md already noted that it calls the pak file I/O routine).
 *   drone_set_catchup(node, offset, size): request = *node; nothing to do when the request
 *   already owns a buffer (+0x48). Otherwise allocate header + payload from the default heap
 *   (0x800974EC with heap 0: size = file record +0x88 header bytes + request +0x40 bytes),
 *   clear the header tail, invalidate the D-cache over the payload, take the pak mutex and
 *   read `size` rounded up to 32 bytes at `offset` of the request's file into the buffer
 *   (0x8000AEC4, libultra osPfsReadWriteFile by its arguments; symbol_addrs name
 *   osPfsGetFileSize). Success: unlock, file record +0x86 = (size != request +0x40). Error:
 *   request +0x74 of the controller = mapped error; 9 hands the node to the delete-file
 *   handler 0x800A2680; otherwise the pak error callback (0x80144008) decides retry, and a
 *   node no longer queued on its port's list drops its buffer.
 * Lock / unlock inline as in 0x800A2680 (hand/AdjustSpeed.c). The heap free 0x80095FD8 is
 * an IPA callee: buffer in $a1, 0 in $a2 (stale $a0 never read); C signature (buffer, flag). */
#include "types.h"

extern s8 gSyncInitFlag;
extern u8 D_801497D0[];
extern u8 D_801527E4[];
extern s8 D_8011EAE8;
extern u8 player_slots[];
extern u8 gObjectArrayStart[];
extern void (*D_80144008)(s32 port, s32 error, s32 a2, s32 a3, s8 *retry, s8 *status, void (*cb)(void));
extern u8 gPlayerCarState2[];
extern void func_8008A6A4(void);
extern void osCreateMesgQueue(void *mq, void *buf, s32 count);
extern s32 osJamMesg(void *mq, void *msg, s32 flag);
extern s32 osRecvMesg(void *mq, void *msg, s32 flag);
extern void osInvalDCache(void *addr, s32 len);
extern void *memset(void *dst, s32 c, u32 n);
extern u32 *audio_task_complete(void *heap, u32 size);
extern s32 osPfsGetFileSize(void *pfs, s32 file_no, s32 flag, s32 offset, s32 size, u8 *buf);
extern s32 func_800A1E94(s32 err);
extern void AdjustSpeed(u8 *node);
extern void audio_reverb_update(u32 buffer, s32 flag);   /* IPA: buffer in a1, flag in a2 (ipa_maps 80095FD8 a1,a2) */

void drone_set_catchup(u8 *node, s32 offset, s32 size)
{
    u8 *req;
    u8 *file;
    u8 *ctl;
    u8 *cur;
    u32 port;
    u32 index;
    u32 rounded;
    u32 *h;
    u32 buf;
    s32 result;
    s32 msg1;
    s32 msg2;
    s8 retry;
    s8 status;

    req = *(u8 **)node;
    port = req[0x10];
    index = req[0x11];
    if (*(u32 *)(req + 0x48) != 0) {
        return;
    }
    file = player_slots + port * 0x304 + index * 0x28;
    h = audio_task_complete(0, *(u16 *)(file + 0x88) + *(u32 *)(req + 0x40));
    *(u32 **)(req + 0x48) = h;
    memset((u8 *)(*h + *(u32 *)(req + 0x40)), 0, *(u16 *)(file + 0x88));
    osInvalDCache((void *)**(u32 **)(req + 0x48), *(s32 *)(req + 0x40));
    if (gSyncInitFlag == 0) {
        gSyncInitFlag = 1;
        osCreateMesgQueue(D_801497D0, D_801527E4, 1);
        osJamMesg(D_801497D0, 0, 0);
    }
    osRecvMesg(D_801497D0, &msg1, 1);
    ctl = player_slots + port * 0x304;
    rounded = ((u32)(size + 31) >> 5) << 5;
    for (;;) {
        result = osPfsGetFileSize(ctl + 0xC, index, 0, offset, rounded, (u8 *)**(u32 **)(req + 0x48));
        if (result == 0) {
            osJamMesg(D_801497D0, 0, 0);
            file[0x86] = (u32)size != *(u32 *)(req + 0x40);
            return;
        }
        *(s32 *)(ctl + 0x74) = func_800A1E94(result);
        if (*(s32 *)(ctl + 0x74) == 9) {
            osJamMesg(D_801497D0, 0, 0);
            AdjustSpeed(node);
            return;
        }
        osJamMesg(D_801497D0, 0, 0);
        D_8011EAE8 = port;
        D_80144008(port, *(s32 *)(ctl + 0x74), 0, 0, &retry, &status, func_8008A6A4);
        D_8011EAE8 = -1;
        if (gSyncInitFlag == 0) {
            gSyncInitFlag = 1;
            osCreateMesgQueue(D_801497D0, D_801527E4, 1);
            osJamMesg(D_801497D0, 0, 0);
        }
        osRecvMesg(D_801497D0, &msg2, 1);
        if (retry == 0) {
            break;
        }
    }
    cur = *(u8 **)(gObjectArrayStart + port * 16 + 8);
    while (cur != 0) {
        if (node == cur) {
            buf = *(u32 *)(req + 0x48);
            if (buf != 0) {
                osRecvMesg(gPlayerCarState2, 0, 1);
                audio_reverb_update(buf, 0);
                osJamMesg(gPlayerCarState2, 0, 0);
                *(u32 *)(req + 0x48) = 0;
            }
            break;
        }
        cur = **(u8 ***)cur;
    }
    osJamMesg(D_801497D0, 0, 0);
}
