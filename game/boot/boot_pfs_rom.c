/*
 * boot_pfs_rom — the kernel port of the Controller Pak and controller code (boot_pfs.c, boot_libultra.c), and the library's internals under
 * their ROM names.
 *
 * boot_pfs.c and boot_libultra.c are typed: OSPfs *, OSMesgQueue *, byte buffers. What they ask of the kernel and the hardware is
 * the port of boot_pfs.h, implemented here on the platform (nat_platform.h queues, clock, SI DMA):
 *
 *   - the SI access queue (one token) and the eeprom timer queue that osContInit creates
 *   - the PIF transfers (__osSiRawStartDma) of the controller packets and of the pak and motor blocks
 *   - waits on the SI event queue, the clock (osGetTime, osGetCount, __osSetCompare), a timer message, the power-on wait of osContInit
 *
 * The functions of the library that have no caller outside it (the page, inode, ID, checksum and PIF channel helpers) are defined
 * under the names of the ROM functions they are, on the same typed arguments as the pfs_* helpers they run.
 *
 * ROM: none (C helper)
 */
#include "boot.h"
#include "native/nat_kernel_view.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "boot_libultra.h"

s32 __osSiRawStartDma(s32 direction, void *buffer);   /* boot_os.c: the PIF transfer */
void __osSetCompare(uint32_t value);                   /* native/nat_hw.c */

/* ================= the kernel port on the platform ================= */
OSMesgQueue *pfs_si_queue(void) { return boot_si_message_queue(); }

/* BOOT_PFS_TRACE=1: one stderr line per call of a library entry point the game calls (the pak gate counts them, tools/gate/pak.sh) */
int32_t pfs_trace(const char *name, int32_t result)
{
    static int enabled = -1;

    if (enabled < 0) enabled = getenv("BOOT_PFS_TRACE") != NULL;
    if (enabled) fprintf(stderr, "[pfs] field %u %s() = %d\n", boot_os_field(), name, result);
    return result;
}

/* the SI access queue (libultra's __osSiAccessQueue: one token) and the eeprom timer queue */
static OSMesgQueue s_si_access_queue, s_eeprom_queue;
static OSMesg s_si_access_slot[1], s_eeprom_slot[1];
/* the two queues for a serializer (native/nat_kernel_view.h) */
OSMesgQueue *pfs_rom_queue_object(int eeprom) { return eeprom ? &s_eeprom_queue : &s_si_access_queue; }
/* the entry's .bss clear on a reset (boot_spine.c bsp_entry): __osSiAccessQueue (original's 0x80037C98, slot 0x80037C90) and the eeprom timer queue (0x80037B08,
 * slot original's 0x80037B20) to zero; osContInit makes them again */
void pfs_rom_bss_clear(void)
{
    nat_queue_zero(&s_si_access_queue);
    nat_queue_zero(&s_eeprom_queue);
    memset(s_si_access_slot, 0, sizeof s_si_access_slot);
    memset(s_eeprom_slot, 0, sizeof s_eeprom_slot);
}

void kport_si_queue_create(void)
{
    osCreateMesgQueue(&s_si_access_queue, s_si_access_slot, 1);
    osSendMesg(&s_si_access_queue, NULL, OS_MESG_NOBLOCK);
}
void kport_si_queue_take(void) { osRecvMesg(&s_si_access_queue, NULL, OS_MESG_BLOCK); }
void kport_si_queue_give(void) { osSendMesg(&s_si_access_queue, NULL, OS_MESG_NOBLOCK); }
void kport_eeprom_queue_create(void) { osCreateMesgQueue(&s_eeprom_queue, s_eeprom_slot, 1); }

s32 kport_si_dma(int dir, uint8_t pif[64])
{
    return __osSiRawStartDma(dir, pif);
}
void kport_wait_si(OSMesgQueue *mq) { osRecvMesg(mq, NULL, OS_MESG_BLOCK); }
u64 kport_get_time(void) { return osGetTime(); }
u32 kport_count(void) { return osGetCount(); }
void kport_set_compare(u32 value) { __osSetCompare(value); }
void kport_send_mesg(OSMesgQueue *mq, u32 msg) { osSendMesg(mq, (OSMesg)(uintptr_t)msg, OS_MESG_NOBLOCK); }

/* osContInit before its 500 ms deadline: a one-slot queue and a timer whose message ends the wait */
void kport_power_on_wait(u64 counts)
{
    OSTimer timer;
    OSMesgQueue queue;
    OSMesg slot[1];

    osCreateMesgQueue(&queue, slot, 1);
    bl_set_timer(&timer, counts, 0, &queue, 0);
    osRecvMesg(&queue, NULL, OS_MESG_BLOCK);
}

void pfs_port_si_access_get(void) { bl_si_get_access(); }
void pfs_port_si_access_release(void) { bl_si_rel_access(); }
void pfs_port_pif_write(int buffer, const uint8_t pif[64])
{
    (void)buffer;
    __osSiRawStartDma(OS_WRITE, (void *)pif);
}
void pfs_port_pif_read(int buffer, uint8_t pif[64])
{
    (void)buffer;
    __osSiRawStartDma(OS_READ, pif);
}
void pfs_port_queue_wait(OSMesgQueue *mq) { kport_wait_si(mq); }
uint32_t pfs_port_count(void) { return kport_count(); }

/* ================= the library's internals under their ROM names ================= */
uint8_t __osContAddressCrc(uint16_t address) { return pfs_address_crc(address); }
uint8_t __osContDataCrc(const uint8_t data[32]) { return pfs_data_crc(data); }
void __osPfsRequestOneChannel(int32_t channel, uint8_t cmd)
{
    if (channel < PFS_CHANNELS) pfs_request_one(channel, cmd);
}
void __osPfsGetOneChannelData(int32_t channel, OSContStatus *data)
{
    if (channel < 56) pfs_get_one(channel, data);
}
int32_t __osPfsGetStatus(OSMesgQueue *mq, int32_t channel) { return pfs_get_status(mq, channel); }
int32_t __osContRamRead(OSMesgQueue *mq, int32_t channel, uint16_t address, uint8_t buffer[32])
{
    return pfs_ram_read(mq, channel, address, buffer);
}
int32_t __osContRamWrite(OSMesgQueue *mq, int32_t channel, uint16_t address, const uint8_t buffer[32], int32_t force)
{
    return pfs_ram_write(mq, channel, address, buffer, force);
}
int32_t __osPfsSelectBank(OSPfs *pfs, uint8_t bank) { return pfs_select_bank(pfs, bank); }
uint16_t __osSumcalc(const uint8_t *ptr, int32_t length) { return pfs_sumcalc(ptr, length); }
void __osIdCheckSum(const uint8_t id[32], uint16_t *csum, uint16_t *icsum) { pfs_id_checksum(id, csum, icsum); }
int32_t __osRepairPackId(OSPfs *pfs, const uint8_t bad[32], uint8_t newid[32]) { return pfs_repair_pack_id(pfs, bad, newid); }
int32_t __osCheckPackId(OSPfs *pfs, uint8_t temp[32]) { return pfs_check_pack_id(pfs, temp); }
int32_t __osGetId(OSPfs *pfs) { return pfs_get_id(pfs); }
int32_t __osCheckId(OSPfs *pfs) { return pfs_check_id(pfs); }
int32_t __osPfsRWInode(OSPfs *pfs, PfsInode *inode, uint8_t flag, uint8_t bank) { return pfs_rw_inode(pfs, inode, flag, bank); }
int32_t __osPfsCheckRamArea(OSPfs *pfs) { return pfs_check_ram_area(pfs); }
void _MakeMotorData(int32_t channel, uint8_t *mdata) { pfs_make_motor_data(channel, mdata); }
int32_t __osPfsReleasePages(OSPfs *pfs, PfsInode *inode, uint8_t start_page, uint8_t bank, uint16_t *last_page)
{
    return pfs_release_pages(pfs, inode, start_page, bank, last_page);
}
int32_t __osPfsDeclearPage(OSPfs *pfs, PfsInode *inode, int32_t file_size_in_pages, int32_t *first_page, uint8_t bank,
                           int32_t *decleared, int32_t *last_page)
{
    return pfs_declear_page(pfs, inode, file_size_in_pages, first_page, bank, decleared, last_page);
}
int32_t __osPfsGetNextPage(OSPfs *pfs, uint8_t *bank, PfsInode *inode, uint16_t *page)
{
    return pfs_get_next_page(pfs, bank, inode, page);
}
int32_t corrupted_init(OSPfs *pfs, PfsInodeCache *cache) { return pfs_corrupted_init(pfs, cache); }
int32_t corrupted(OSPfs *pfs, uint16_t fpage, PfsInodeCache *cache) { return pfs_corrupted(pfs, fpage, cache); }
