/*
 * osPiStartDma -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The platform's osPiStartDma (game/native/nat_hw.c) takes host records: the request (OSIoMesg), the destination bytes and the completion queue. In the
 * original the caller's records are N64 words: the request at a0 (libultra OSIoMesg, 24 bytes: type u16, pri u8, status u8, retQueue, dramAddr, devAddr,
 * size, piHandle), the destination at a4, the queue at a6 (OSMesgQueue, 24 bytes: mtqueue, fullqueue, validCount, first, msgCount, msg). The entry gives
 * the function host records holding those words, a byte window over the destination, and the cartridge of the resources folder ($RUSH_RESOURCES, which
 * dc_main opens): the game's boot (boot_os.c boot_run) installs the same device, the loaders' cartridge read. The words the call changed go back through
 * the address accessors at the switch point of the completion message's send (where the recording's DMA thread takes the message and starts the next
 * request through the same request record) and when the call returns.
 */
#include "native/nat.h"
#include "native/nat_hw.h"
#include "native/nat_kernel_view.h"
#include "nat_buf.h"
#include "../tools/native/harness/nat_thunk.h"

int gc_res_cart_read(u32 rom, void *dst, u32 len);   /* game/core/core.c: the manifest's cartridge bytes */

#define DC_PI_SLOTS 256u

static int dc_pi_cart_read(u32 rom, void *dst, u32 len) { return gc_res_cart_read(rom, dst, len); }

/* the call's records and the values last written to their words */
static struct {
    u32 mb, dram, mq, buf;
    OSIoMesg mesg, mesg0;
    OSMesgQueue queue, queue0;
    OSMesg slots[DC_PI_SLOTS], slots0[DC_PI_SLOTS];
    NatWin win;
    u8 *bytes;
    void (*next_hook)(NatSwitchPoint point);
} dc_pi;

/* the words the call changed since the last write: the destination bytes, the request's fields, the queue's count, first index and slots (a message that
 * is the request is the request's address) */
static void dc_pi_write_back(void)
{
    OSIoMesg *m = &dc_pi.mesg, *m0 = &dc_pi.mesg0;

    if (dc_pi.bytes != NULL)
        for (u32 i = 0; i < dc_pi.win.len; i++)
            if (dc_pi.win.p[i] != dc_pi.win.orig[i]) {
                nt_wr8(dc_pi.dram + i, dc_pi.win.p[i]);
                dc_pi.win.orig[i] = dc_pi.win.p[i];
            }
    if (dc_pi.mb != 0) {
        if (m->hdr.type != m0->hdr.type || m->hdr.pri != m0->hdr.pri || m->hdr.status != m0->hdr.status)
            nt_wr32(dc_pi.mb, (u32)m->hdr.type << 16 | (u32)m->hdr.pri << 8 | m->hdr.status);
        if (m->hdr.retQueue != m0->hdr.retQueue) nt_wr32(dc_pi.mb + 4, m->hdr.retQueue == &dc_pi.queue ? dc_pi.mq : 0);
        if (m->dramAddr != m0->dramAddr) nt_wr32(dc_pi.mb + 8, m->dramAddr == dc_pi.bytes ? dc_pi.dram : 0);
        if (m->devAddr != m0->devAddr) nt_wr32(dc_pi.mb + 0xC, m->devAddr);
        if (m->size != m0->size) nt_wr32(dc_pi.mb + 0x10, m->size);
        if (m->piHandle != m0->piHandle) nt_wr32(dc_pi.mb + 0x14, 0);
        *m0 = *m;
    }
    if (dc_pi.mq != 0) {
        if (dc_pi.queue.validCount != dc_pi.queue0.validCount) nt_wr32(dc_pi.mq + 8, (u32)dc_pi.queue.validCount);
        if (dc_pi.queue.first != dc_pi.queue0.first) nt_wr32(dc_pi.mq + 0xC, (u32)dc_pi.queue.first);
        for (s32 k = 0; k < dc_pi.queue.msgCount; k++)
            if (dc_pi.slots[k] != dc_pi.slots0[k])
                nt_wr32(dc_pi.buf + 4u * (u32)k, dc_pi.slots[k] == (OSMesg)&dc_pi.mesg ? dc_pi.mb : (u32)(uintptr_t)dc_pi.slots[k]);
        dc_pi.queue0 = dc_pi.queue;
        memcpy(dc_pi.slots0, dc_pi.slots, sizeof dc_pi.slots);
    }
}

/* a switch point of the call: what the call did so far is in memory before the recording's other threads act there */
static void dc_pi_switch(NatSwitchPoint point)
{
    dc_pi_write_back();
    if (dc_pi.next_hook) dc_pi.next_hook(point);
}

static PPRet dc_thunk_osPiStartDma(const PPArg *a)
{
    static const NatHwDevices devices = { NULL, NULL, dc_pi_cart_read, NULL, NULL, NULL, NULL, NULL };
    u32 nbytes = a[5].v.i, w;
    PPRet r;

    memset(&r, 0, sizeof r);
    memset(&dc_pi, 0, sizeof dc_pi);
    dc_pi.mb = a[0].v.i;
    dc_pi.dram = a[4].v.i;
    dc_pi.mq = a[6].v.i;
    nat_hw_devices_set(&devices);
    if (dc_pi.mb != 0) {
        w = nt_rd32(dc_pi.mb);
        dc_pi.mesg.hdr.type = (u16)(w >> 16);
        dc_pi.mesg.hdr.pri = (u8)(w >> 8);
        dc_pi.mesg.hdr.status = (u8)w;
        dc_pi.mesg.hdr.retQueue = (OSMesgQueue *)(uintptr_t)nt_rd32(dc_pi.mb + 4);
        dc_pi.mesg.dramAddr = (void *)(uintptr_t)nt_rd32(dc_pi.mb + 8);
        dc_pi.mesg.devAddr = nt_rd32(dc_pi.mb + 0xC);
        dc_pi.mesg.size = nt_rd32(dc_pi.mb + 0x10);
        dc_pi.mesg.piHandle = (void *)(uintptr_t)nt_rd32(dc_pi.mb + 0x14);
    }
    if (dc_pi.mq != 0) {
        u32 count = nt_rd32(dc_pi.mq + 0x10);

        dc_pi.buf = nt_rd32(dc_pi.mq + 0x14);
        dc_pi.queue.validCount = (s32)nt_rd32(dc_pi.mq + 8);
        dc_pi.queue.first = (s32)nt_rd32(dc_pi.mq + 0xC);
        dc_pi.queue.msgCount = (s32)(count <= DC_PI_SLOTS ? count : DC_PI_SLOTS);
        dc_pi.queue.msg = dc_pi.slots;
        for (s32 k = 0; k < dc_pi.queue.msgCount; k++) dc_pi.slots[k] = (OSMesg)(uintptr_t)nt_rd32(dc_pi.buf + 4u * (u32)k);
    }
    dc_pi.mesg0 = dc_pi.mesg;
    dc_pi.queue0 = dc_pi.queue;
    memcpy(dc_pi.slots0, dc_pi.slots, sizeof dc_pi.slots);
    if (dc_pi.dram != 0) dc_pi.bytes = nat_win_open(&dc_pi.win, dc_pi.dram, nbytes);
    dc_pi.next_hook = nat_switch_hook;
    nat_switch_hook = dc_pi_switch;
    r.i = (u32)osPiStartDma(dc_pi.mb != 0 ? &dc_pi.mesg : NULL, (int32_t)a[1].v.i, (int32_t)a[2].v.i, a[3].v.i, dc_pi.bytes, nbytes,
                            dc_pi.mq != 0 ? &dc_pi.queue : NULL);
    nat_switch_hook = dc_pi.next_hook;
    dc_pi_write_back();
    if (dc_pi.bytes != NULL) {
        free(dc_pi.win.p);
        free(dc_pi.win.orig);
    }
    return r;
}
const PPPortInfo dc_info_osPiStartDma = { "osPiStartDma", 0x80008630u, "iiiiiii", 'i', 32, dc_thunk_osPiStartDma, 'g' };
