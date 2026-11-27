/*
 * boot_pfs.h -- the Controller Pak file system and Rumble Pak code (boot_pfs.c) on typed objects, and the port it needs from the kernel.
 *
 * The entry points have the signatures of game/native/nat_platform.h (OSPfs *, OSPfsState *, typed buffers); the helpers of the
 * library (pfs_*) are exported under their ROM names by boot_pfs_rom.c. The kernel side of the code is five calls, the
 * "port": the SI access queue, the two PIF transfers, a wait on the message queue of the pak and the CPU count; boot_pfs_rom.c
 * implements the port on the platform.
 *
 * ROM: none (C helper)
 */
#ifndef BOOT_PFS_H
#define BOOT_PFS_H

#include <stdint.h>
#include "native/nat_platform.h"

enum { PFS_CHANNELS = 4 };                              /* controller ports; a channel outside 0..3 answers PFS_ERR_NOPACK */

/* ---- the kernel port (boot_pfs_rom.c) ----
 * The calls the controller code (boot_libultra.c) and the Controller Pak code (boot_pfs.c) make on the kernel and the hardware, on typed
 * arguments: the platform's queues, the SI DMA and the clock are reached only here. The PIF block of the controller code is a typed
 * 64-byte array. */
void kport_si_queue_create(void);                       /* __osSiCreateAccessQueue: the SI access queue, one token */
void kport_si_queue_take(void);                         /* the token (blocks) */
void kport_si_queue_give(void);
void kport_eeprom_queue_create(void);                   /* osContInit makes the eeprom timer queue */
int32_t kport_si_dma(int dir, uint8_t pif[64]);         /* __osSiRawStartDma: dir 1 sends the block to the PIF, dir 0 gets the answers back */
void kport_wait_si(OSMesgQueue *mq);                    /* osRecvMesg(mq, NULL, OS_MESG_BLOCK) on the SI event queue */
uint64_t kport_get_time(void);                          /* osGetTime */
uint32_t kport_count(void);                             /* osGetCount */
void kport_set_compare(uint32_t value);                 /* __osSetCompare */
void kport_send_mesg(OSMesgQueue *mq, uint32_t msg);    /* osSendMesg(mq, msg, OS_MESG_NOBLOCK) (a timer's message) */
void kport_power_on_wait(uint64_t counts);              /* osContInit's wait for the 500 ms power-on deadline: a timer and a queue of the emulated kernel */
OSMesgQueue *pfs_si_queue(void);                        /* the SI event queue the game's pak and controller code pass */

/* PIF buffers of the pak code: the Controller Pak command block, and one motor block per channel */
enum { PFS_PIF_PAK = 0, PFS_PIF_MOTOR0 = 1 };           /* PFS_PIF_MOTOR0 + channel */
void pfs_port_si_access_get(void);                      /* __osSiGetAccess */
void pfs_port_si_access_release(void);                  /* __osSiRelAccess */
void pfs_port_pif_write(int buffer, const uint8_t pif[64]);   /* __osSiRawStartDma(OS_WRITE) of the block */
void pfs_port_pif_read(int buffer, uint8_t pif[64]);          /* __osSiRawStartDma(OS_READ): the responses come back into pif */
void pfs_port_queue_wait(OSMesgQueue *mq);              /* osRecvMesg(mq, NULL, OS_MESG_BLOCK) */
uint32_t pfs_port_count(void);                          /* osGetCount */
uint8_t pfs_port_last_cmd(void);                        /* __osContLastCmd (shared with the controller code of boot_libultra.c) */
void pfs_port_set_last_cmd(uint8_t cmd);
int32_t pfs_trace(const char *name, int32_t result);    /* BOOT_PFS_TRACE=1: one stderr line "[pfs] field N name() = result" per call of an entry point the game calls; returns result */

/* the accessory's data CRC (boot_pak.c) */
uint8_t boot_pak_crc(const uint8_t *data32);

/* the library's state, for a serializer (boot_pfs.c): the PIF block of the pak commands (__osPfsPifRam), the motor block of a channel (__osMotorPifBuf),
 * the channel of the last pak command (__osPfsLastChannel), the one-bank inode cache with its channel and bank */
struct PfsInode;
uint8_t *boot_pfs_pif_block(void);
uint8_t *boot_pfs_motor_block(int32_t channel);
int32_t *boot_pfs_last_channel(void);
struct PfsInode *boot_pfs_icache_inode(void);
int32_t *boot_pfs_icache_channel(void);
uint8_t *boot_pfs_icache_bank(void);

/* ---- libultra entry points (nat_platform.h has the others) ---- */
int32_t osPfsFindFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name, int32_t *file_no);
int32_t osPfsChecker(OSPfs *pfs);

/* ---- the helpers of the library, by the ROM function each one is ---- */
typedef struct PfsInode { uint16_t page[128]; } PfsInode;   /* __OSInode: the 256-byte inode table of one bank (page[0] low byte: checksum) */
typedef struct PfsInodeCache {                              /* __OSInodeCache of the checker */
    PfsInode inode;
    uint8_t bank;
    uint8_t map[256];
} PfsInodeCache;
typedef struct PfsPackId {                                  /* __OSPackId: the 32-byte ID block of the pak, fields decoded */
    uint32_t repaired;
    uint32_t random;
    uint8_t serial[8];
    uint8_t reserved[8];
    uint16_t deviceid;
    uint8_t banks;
    uint8_t version;
    uint16_t checksum;
    uint16_t inverted_checksum;
} PfsPackId;

uint8_t pfs_address_crc(uint16_t address);                                                  /* __osContAddressCrc */
uint8_t pfs_data_crc(const uint8_t data[32]);                                               /* __osContDataCrc */
void pfs_request_one(int32_t channel, uint8_t cmd);                                         /* __osPfsRequestOneChannel */
void pfs_get_one(int32_t channel, OSContStatus *data);                                      /* __osPfsGetOneChannelData */
int32_t pfs_get_status(OSMesgQueue *mq, int32_t channel);                                   /* __osPfsGetStatus */
int32_t pfs_ram_read(OSMesgQueue *mq, int32_t channel, uint16_t address, uint8_t buffer[32]);                    /* __osContRamRead */
int32_t pfs_ram_write(OSMesgQueue *mq, int32_t channel, uint16_t address, const uint8_t buffer[32], int32_t force); /* __osContRamWrite */
int32_t pfs_select_bank(OSPfs *pfs, uint8_t bank);                                          /* __osPfsSelectBank */
uint16_t pfs_sumcalc(const uint8_t *ptr, int32_t length);                                   /* __osSumcalc */
void pfs_id_checksum(const uint8_t id[32], uint16_t *csum, uint16_t *icsum);                /* __osIdCheckSum */
void pfs_pack_id_decode(const uint8_t raw[32], PfsPackId *id);
void pfs_pack_id_encode(const PfsPackId *id, uint8_t raw[32]);
int32_t pfs_repair_pack_id(OSPfs *pfs, const uint8_t bad[32], uint8_t newid[32]);           /* __osRepairPackId */
int32_t pfs_check_pack_id(OSPfs *pfs, uint8_t temp[32]);                                    /* __osCheckPackId */
int32_t pfs_get_id(OSPfs *pfs);                                                             /* __osGetId */
int32_t pfs_check_id(OSPfs *pfs);                                                           /* __osCheckId */
int32_t pfs_rw_inode(OSPfs *pfs, PfsInode *inode, uint8_t flag, uint8_t bank);              /* __osPfsRWInode */
int32_t pfs_check_ram_area(OSPfs *pfs);                                                     /* __osPfsCheckRamArea */
void pfs_make_motor_data(int32_t channel, uint8_t *mdata);                                  /* _MakeMotorData */
int32_t pfs_release_pages(OSPfs *pfs, PfsInode *inode, uint8_t start_page, uint8_t bank, uint16_t *last_page);   /* __osPfsReleasePages */
int32_t pfs_declear_page(OSPfs *pfs, PfsInode *inode, int32_t file_size_in_pages, int32_t *first_page, uint8_t bank,
                         int32_t *decleared, int32_t *last_page);                           /* __osPfsDeclearPage */
int32_t pfs_get_next_page(OSPfs *pfs, uint8_t *bank, PfsInode *inode, uint16_t *page);      /* __osPfsGetNextPage */
int32_t pfs_corrupted_init(OSPfs *pfs, PfsInodeCache *cache);                               /* __osPfsCheckPages */
int32_t pfs_corrupted(OSPfs *pfs, uint16_t fpage, PfsInodeCache *cache);                    /* __osPfsPageCheck */

/* ---- the same helpers under the ROM function names (boot_pfs_rom.c) ---- */
uint8_t __osContAddressCrc(uint16_t address);
uint8_t __osContDataCrc(const uint8_t data[32]);
void __osPfsRequestOneChannel(int32_t channel, uint8_t cmd);
void __osPfsGetOneChannelData(int32_t channel, OSContStatus *data);
int32_t __osPfsGetStatus(OSMesgQueue *mq, int32_t channel);
int32_t __osContRamRead(OSMesgQueue *mq, int32_t channel, uint16_t address, uint8_t buffer[32]);
int32_t __osContRamWrite(OSMesgQueue *mq, int32_t channel, uint16_t address, const uint8_t buffer[32], int32_t force);
int32_t __osPfsSelectBank(OSPfs *pfs, uint8_t bank);
uint16_t __osSumcalc(const uint8_t *ptr, int32_t length);
void __osIdCheckSum(const uint8_t id[32], uint16_t *csum, uint16_t *icsum);
int32_t __osRepairPackId(OSPfs *pfs, const uint8_t bad[32], uint8_t newid[32]);
int32_t __osCheckPackId(OSPfs *pfs, uint8_t temp[32]);
int32_t __osGetId(OSPfs *pfs);
int32_t __osCheckId(OSPfs *pfs);
int32_t __osPfsRWInode(OSPfs *pfs, PfsInode *inode, uint8_t flag, uint8_t bank);
int32_t __osPfsCheckRamArea(OSPfs *pfs);
void _MakeMotorData(int32_t channel, uint8_t *mdata);
int32_t __osPfsReleasePages(OSPfs *pfs, PfsInode *inode, uint8_t start_page, uint8_t bank, uint16_t *last_page);
int32_t __osPfsDeclearPage(OSPfs *pfs, PfsInode *inode, int32_t file_size_in_pages, int32_t *first_page, uint8_t bank,
                           int32_t *decleared, int32_t *last_page);
int32_t __osPfsGetNextPage(OSPfs *pfs, uint8_t *bank, PfsInode *inode, uint16_t *page);
int32_t corrupted_init(OSPfs *pfs, PfsInodeCache *cache);
int32_t corrupted(OSPfs *pfs, uint16_t fpage, PfsInodeCache *cache);
#endif
