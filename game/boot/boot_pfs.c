/*
 * boot_pfs — libultra's Controller Pak file system and Rumble Pak code.
 *
 * Hand ports of the osPfs and osMotor library: pak initialisation (osPfsInitPak and the ID
 * check and repair), osPfsFindFile, osPfsFileState, osPfsDeleteFile, osPfsAllocateFile,
 * osPfsReadWriteFile, free-block counting, the checker (osPfsChecker), osMotorInit and
 * osMotorAccess. Where there is no decomp C they are written from the ROM words
 * (__osPfsRWInode, __osContRamWrite, the two CRCs, osPfsRepairId). The ROM's symbol names
 * are partly wrong for this library, so each function carries its libultra identity.
 *
 * The code works on typed objects: the OSPfs of the game (nat_platform.h), OSPfsState, the
 * directory entry, the inode table of a bank and the pack ID as native structs, 32-byte pak
 * blocks and the game's buffers as byte arrays. Multi-byte values of a pak block are
 * big-endian on the pak; they are converted at the block boundary only (dir_decode /
 * dir_encode, pfs_pack_id_decode / pfs_pack_id_encode, the inode blocks of pfs_rw_inode).
 * The hardware is reached through the five calls of the port (boot_pfs.h: the SI access
 * queue, the PIF transfers, a wait on the pak's message queue, the CPU count and the last
 * controller command), so the accessory sees the game's own sequence of pak commands, CRCs
 * and retries. The library's own state is native: the PIF block of the Controller Pak
 * (__osPfsPifRam), one motor block per channel (__osMotorPifBuf), the inode cache of one
 * bank and the channel of the last pak command (__osPfsLastChannel).
 * A channel outside 0..3 is not a controller: the commands that take one answer
 * PFS_ERR_NOPACK (the ROM wrote past its PIF buffer).
 * A page number of a chain that points past the 128 entries of a table reads and writes
 * the table modulo 128 (the ROM read the stack bytes behind its inode buffer).
 *
 * ROM: none (C helper)
 */
#include "boot_pfs.h"
#include <string.h>

/* libultra constants (PR/os_pfs.h, os_cont.h) */
enum { PFS_EOF = 1, PFS_PAGE_NOT_USED = 3, BLOCKSIZE = 32, PFS_BLOCKS_PER_PAGE = 8, PFS_MAX_BANKS = 62 };
enum { PFS_ID_0AREA = 1, PFS_ID_1AREA = 3, PFS_ID_2AREA = 4, PFS_ID_3AREA = 6, PFS_LABEL_AREA = 7, DEF_DIR_PAGES = 2 };
enum { CONT_BLOCK_DETECT = 0x400, CONT_BLOCK_RUMBLE = 0x600, DIR_STATUS_OCCUPIED = 2 };
enum { CONT_ADDR_CRC_ER = 4 };
enum { PFS_PIF_BYTES = 64, PFS_PIF_STATUS = 0x3C, PFS_INODE_PAGES = 128, PFS_MAX_DIR = 16 };

/* the entry points of the game are the traced wrappers at the end of the file; the library calls the bodies */
static int32_t osPfsChecker_run(OSPfs *pfs);
static int32_t osPfsFindFile_run(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name, int32_t *file_no);

#define ERRCK(e) do { ret = (e); if (ret != 0) return ret; } while (0)
#define SET_ACTIVEBANK_TO_ZERO(pfs) do { if ((pfs)->activebank != 0) ERRCK(pfs_select_bank((pfs), 0)); } while (0)

/* __OSInodeUnit: the bank in the high byte, the page in the low byte */
#define IBANK(u)       ((uint8_t)((u) >> 8))
#define IPG(u)         ((uint8_t)(u))
#define MKIP(b, pg)    ((uint16_t)(((b) << 8) | ((pg) & 0xFF)))
#define PAGE(ino, pg)  ((ino)->page[(pg) & (PFS_INODE_PAGES - 1)])

/* __OSDir: one 32-byte directory entry */
typedef struct PfsDirEntry {
    uint32_t game_code;
    uint16_t company_code;
    uint16_t start_page;
    uint8_t status;
    uint8_t reserved;
    uint16_t data_sum;
    uint8_t ext_name[4];
    uint8_t game_name[16];
} PfsDirEntry;

/* ---- the library's state ------------------------------------------------------------ */
static uint8_t pif_pak[PFS_PIF_BYTES];                  /* __osPfsPifRam */
static uint8_t pif_motor[PFS_CHANNELS][PFS_PIF_BYTES];  /* __osMotorPifBuf */
static int32_t last_channel;                            /* __osPfsLastChannel */
static struct {                                         /* the one-bank inode cache */
    PfsInode inode;
    int32_t channel;
    uint8_t bank;
} icache;

/* for a serializer (the per-function harness, tools/native/harness/state_native.c): the library's state in the original's layouts */
uint8_t *boot_pfs_pif_block(void) { return pif_pak; }
uint8_t *boot_pfs_motor_block(int32_t channel) { return pif_motor[channel]; }
int32_t *boot_pfs_last_channel(void) { return &last_channel; }
PfsInode *boot_pfs_icache_inode(void) { return &icache.inode; }
/* the entry's .bss clear on a reset (boot_spine.c bsp_entry): the library's state (__osPfsPifRam original's 0x80037F60, __osMotorPifBuf 0x80037B30, __osPfsLastChannel
 * original's 0x8003C4C0, the inode cache 0x80037CB0 with its channel and bank) to zero */
void boot_pfs_bss_clear(void)
{
    memset(pif_pak, 0, sizeof pif_pak);
    memset(pif_motor, 0, sizeof pif_motor);
    last_channel = 0;
    memset(&icache, 0, sizeof icache);
}
int32_t *boot_pfs_icache_channel(void) { return &icache.channel; }
uint8_t *boot_pfs_icache_bank(void) { return &icache.bank; }

/* ---- big-endian pak bytes ----------------------------------------------------------- */
static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void put_be16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put_be32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }

static void dir_decode(const uint8_t raw[32], PfsDirEntry *d)
{
    d->game_code = be32(raw + 0);
    d->company_code = be16(raw + 4);
    d->start_page = be16(raw + 6);
    d->status = raw[8];
    d->reserved = raw[9];
    d->data_sum = be16(raw + 0xA);
    memcpy(d->ext_name, raw + 0xC, 4);
    memcpy(d->game_name, raw + 0x10, 16);
}
static void dir_encode(const PfsDirEntry *d, uint8_t raw[32])
{
    put_be32(raw + 0, d->game_code);
    put_be16(raw + 4, d->company_code);
    put_be16(raw + 6, d->start_page);
    raw[8] = d->status;
    raw[9] = d->reserved;
    put_be16(raw + 0xA, d->data_sum);
    memcpy(raw + 0xC, d->ext_name, 4);
    memcpy(raw + 0x10, d->game_name, 16);
}

void pfs_pack_id_decode(const uint8_t raw[32], PfsPackId *id)
{
    id->repaired = be32(raw + 0);
    id->random = be32(raw + 4);
    memcpy(id->serial, raw + 8, 8);
    memcpy(id->reserved, raw + 0x10, 8);
    id->deviceid = be16(raw + 0x18);
    id->banks = raw[0x1A];
    id->version = raw[0x1B];
    id->checksum = be16(raw + 0x1C);
    id->inverted_checksum = be16(raw + 0x1E);
}
void pfs_pack_id_encode(const PfsPackId *id, uint8_t raw[32])
{
    put_be32(raw + 0, id->repaired);
    put_be32(raw + 4, id->random);
    memcpy(raw + 8, id->serial, 8);
    memcpy(raw + 0x10, id->reserved, 8);
    put_be16(raw + 0x18, id->deviceid);
    raw[0x1A] = id->banks;
    raw[0x1B] = id->version;
    put_be16(raw + 0x1C, id->checksum);
    put_be16(raw + 0x1E, id->inverted_checksum);
}

/* an inode table is read and written as eight 32-byte blocks of big-endian halfwords */
static void inode_block_encode(const PfsInode *ino, int block, uint8_t raw[32])
{
    for (int k = 0; k < 16; k++) put_be16(raw + 2 * k, ino->page[block * 16 + k]);
}
static void inode_block_decode(const uint8_t raw[32], int block, PfsInode *ino)
{
    for (int k = 0; k < 16; k++) ino->page[block * 16 + k] = be16(raw + 2 * k);
}
/* the checksum byte of a table: the byte sum of the entries from `offset` on, low byte */
static uint8_t inode_sum(const PfsInode *ino, int offset)
{
    uint32_t sum = 0;
    for (int j = offset; j < PFS_INODE_PAGES; j++) sum += (uint32_t)(ino->page[j] >> 8) + (ino->page[j] & 0xFF);
    return (uint8_t)sum;
}
static uint8_t inode_stored_sum(const PfsInode *ino) { return (uint8_t)(ino->page[0] & 0xFF); }
static void inode_set_sum(PfsInode *ino, uint8_t sum) { ino->page[0] = (uint16_t)((ino->page[0] & 0xFF00) | sum); }

static int check_ipage(const OSPfs *pfs, uint16_t ip)    /* CHECK_IPAGE */
{
    return ip >= (uint32_t)pfs->inode_start_page && IBANK(ip) < pfs->banks && IPG(ip) >= 1 && IPG(ip) < 0x80;
}

/* ---- the joybus layer --------------------------------------------------------- */
/* ROM: 0x8000F9F0 __osContAddressCrc (decomp name: same): the 5-bit CRC of block
 * address bits 10..0, then five zero bits (polynomial 0x15) */
uint8_t pfs_address_crc(uint16_t addr)
{
    uint32_t crc = 0;
    for (uint32_t m = 0x400; m; m >>= 1) {
        uint32_t t = crc << 1;
        if (addr & m) crc = (t & 0x20) ? t ^ 0x14 : t + 1;
        else crc = (t & 0x20) ? t ^ 0x15 : t;
    }
    for (int i = 0; i < 5; i++) { uint32_t t = crc << 1; crc = (t & 0x20) ? t ^ 0x15 : t; }
    return (uint8_t)(crc & 0x1F);
}
/* ROM: 0x8000FAC0 __osContDataCrc (decomp name: same): CRC-8 (0x85) of 32 bytes;
 * the accessory computes the same (boot_pak_crc) */
uint8_t pfs_data_crc(const uint8_t data[32])
{
    return boot_pak_crc(data);
}

static int channel_ok(int32_t channel) { return channel >= 0 && channel < PFS_CHANNELS; }

/* write the block, wait, read the responses, wait */
static void si_cycle(OSMesgQueue *mq, int buffer, uint8_t pif[PFS_PIF_BYTES])
{
    pfs_port_pif_write(buffer, pif);
    pfs_port_queue_wait(mq);
    pfs_port_pif_read(buffer, pif);
    pfs_port_queue_wait(mq);
}

/* ROM: 0x8000E6F0 __osPfsRequestOneChannel (decomp __osContBuildRequest): a status
 * request {01 03 cmd FF FF FF} for `channel` only (channel zero bytes before) */
void pfs_request_one(int32_t channel, uint8_t cmd)
{
    pfs_port_set_last_cmd(0xFE);
    put_be32(pif_pak + PFS_PIF_STATUS, 1);
    int p = 0;
    for (int32_t i = 0; i < channel; i++) pif_pak[p++] = 0;
    const uint8_t f[6] = { 1, 3, cmd, 0xFF, 0xFF, 0xFF };
    memcpy(pif_pak + p, f, 6);
    pif_pak[p + 6] = 0xFE;
}
/* ROM: 0x8000E7B4 __osPfsGetOneChannelData (decomp __osContParseResponse) -> OSContStatus */
void pfs_get_one(int32_t channel, OSContStatus *data)
{
    const uint8_t *p = pif_pak + (channel > 0 ? channel : 0);
    uint8_t err = (uint8_t)((p[1] & 0xC0) >> 4);
    data->errnum = err;
    if (err != 0) return;
    data->type = (uint16_t)(p[4] << 8 | p[3]);
    data->status = p[5];
}
/* ROM: 0x8000E620 __osPfsGetStatus (decomp osContStartReadData): is a pak in
 * `channel`, and is it the same one. Invalidates the inode cache. */
int32_t pfs_get_status(OSMesgQueue *mq, int32_t channel)
{
    OSContStatus data = { 0, 0, 0 };
    if (!channel_ok(channel)) return PFS_ERR_NOPACK;
    icache.bank = 0xFA;
    pfs_request_one(channel, 0);
    si_cycle(mq, PFS_PIF_PAK, pif_pak);
    pfs_get_one(channel, &data);
    uint8_t st = data.status, err = data.errnum;
    if ((st & CONT_CARD_ON) && (st & CONT_CARD_PULL)) return PFS_ERR_NEW_PACK;
    if (err != 0 || !(st & CONT_CARD_ON)) return PFS_ERR_NOPACK;
    if (st & CONT_ADDR_CRC_ER) return PFS_ERR_CONTRFAIL;
    return 0;
}

/* ROM: 0x8000E8D0 __osContRamRead (decomp name: same): one 32-byte block, up to
 * three tries on a data CRC error */
int32_t pfs_ram_read(OSMesgQueue *mq, int32_t channel, uint16_t address, uint8_t buffer[32])
{
    int32_t ret = 0, retry = 2;
    if (!channel_ok(channel)) return PFS_ERR_NOPACK;
    pfs_port_si_access_get();
    do {
        int p = 0;
        if (pfs_port_last_cmd() != 2 || last_channel != channel) {
            pfs_port_set_last_cmd(2);
            last_channel = channel;
            for (int32_t i = 0; i < channel; i++) pif_pak[p++] = 0;
            put_be32(pif_pak + PFS_PIF_STATUS, 1);
            pif_pak[p + 0] = 0xFF; pif_pak[p + 1] = 3; pif_pak[p + 2] = 0x21; pif_pak[p + 3] = 2;
            pif_pak[p + 0x26] = 0xFF;
            pif_pak[p + 0x27] = 0xFE;
        } else {
            p += channel;
        }
        pif_pak[p + 4] = (uint8_t)(address >> 3);
        pif_pak[p + 5] = (uint8_t)((address << 5) | pfs_address_crc(address));
        si_cycle(mq, PFS_PIF_PAK, pif_pak);
        ret = (pif_pak[p + 2] & 0xC0) >> 4;
        if (!ret) {
            if (pfs_data_crc(pif_pak + p + 6) != pif_pak[p + 0x26]) {
                ret = pfs_get_status(mq, channel);
                if (ret) break;
                ret = PFS_ERR_CONTRFAIL;
            } else {
                memcpy(buffer, pif_pak + p + 6, BLOCKSIZE);
            }
        } else {
            ret = PFS_ERR_NOPACK;
        }
    } while (ret == PFS_ERR_CONTRFAIL && retry-- >= 0);
    pfs_port_si_access_release();
    return ret;
}

/* ROM: 0x8000F680 __osContRamWrite (decomp: no C; ROM words): one 32-byte block;
 * the ID / label area (blocks 1..6) only with force (block 0, the bank test
 * area, always) */
int32_t pfs_ram_write(OSMesgQueue *mq, int32_t channel, uint16_t address, const uint8_t buffer[32], int32_t force)
{
    int32_t ret = 0, retry = 2;
    if (force != 1 && address < PFS_LABEL_AREA && address != 0) return 0;
    if (!channel_ok(channel)) return PFS_ERR_NOPACK;
    pfs_port_si_access_get();
    do {
        int p = 0;
        if (pfs_port_last_cmd() != 3 || last_channel != channel) {
            pfs_port_set_last_cmd(3);
            last_channel = channel;
            for (int32_t i = 0; i < channel; i++) pif_pak[p++] = 0;
            put_be32(pif_pak + PFS_PIF_STATUS, 1);
            pif_pak[p + 0] = 0xFF; pif_pak[p + 1] = 0x23; pif_pak[p + 2] = 1; pif_pak[p + 3] = 3;
            pif_pak[p + 0x26] = 0xFF;
            pif_pak[p + 0x27] = 0xFE;
        } else {
            p += channel;
        }
        pif_pak[p + 4] = (uint8_t)(address >> 3);
        pif_pak[p + 5] = (uint8_t)((address << 5) | pfs_address_crc(address));
        memcpy(pif_pak + p + 6, buffer, BLOCKSIZE);
        pfs_port_pif_write(PFS_PIF_PAK, pif_pak);
        uint8_t crc = pfs_data_crc(buffer);
        pfs_port_queue_wait(mq);
        pfs_port_pif_read(PFS_PIF_PAK, pif_pak);
        pfs_port_queue_wait(mq);
        ret = (pif_pak[p + 2] & 0xC0) >> 4;
        if (!ret) {
            if (crc != pif_pak[p + 0x26]) {
                ret = pfs_get_status(mq, channel);
                if (ret) break;
                ret = PFS_ERR_CONTRFAIL;
            }
        } else {
            ret = PFS_ERR_NOPACK;
        }
    } while (ret == PFS_ERR_CONTRFAIL && retry-- >= 0);
    pfs_port_si_access_release();
    return ret;
}

/* ROM: 0x8000E850 __osPfsSelectBank (decomp name: same) */
int32_t pfs_select_bank(OSPfs *pfs, uint8_t bank)
{
    uint8_t block[BLOCKSIZE];
    memset(block, bank, BLOCKSIZE);
    int32_t ret = pfs_ram_write(pfs->queue, pfs->channel, CONT_BLOCK_DETECT, block, 0);
    if (ret == 0) pfs->activebank = bank;
    return ret;
}

/* ---- pack ID ------------------------------------------------------------------ */
/* ROM: 0x8000EB00 __osSumcalc */
uint16_t pfs_sumcalc(const uint8_t *ptr, int32_t length)
{
    uint32_t sum = 0;
    for (int32_t i = 0; i < length; i++) sum += ptr[i];
    return (uint16_t)(sum & 0xFFFF);
}
/* ROM: 0x8000EB74 __osIdCheckSum: 14 halfwords, sum and sum of complements */
void pfs_id_checksum(const uint8_t id[32], uint16_t *csum, uint16_t *icsum)
{
    uint16_t c = 0, ic = 0;
    for (int j = 0; j < 28; j += 2) { uint16_t d = be16(id + j); c += d; ic += (uint16_t)~d; }
    *csum = c; *icsum = ic;
}
/* ROM: 0x8000EC70 __osRepairPackId (decomp __osRepairId): count the banks by
 * writing / reading back block 0 of each, then write a new ID to the four
 * ID blocks */
int32_t pfs_repair_pack_id(OSPfs *pfs, const uint8_t badraw[32], uint8_t newraw[32])
{
    static const uint16_t index[4] = { PFS_ID_0AREA, PFS_ID_1AREA, PFS_ID_2AREA, PFS_ID_3AREA };
    uint8_t temp[BLOCKSIZE], comp[BLOCKSIZE];
    PfsPackId bad, id;
    int32_t ret = 0;
    int i, j = 0;
    pfs_pack_id_decode(badraw, &bad);
    id.repaired = 0xFFFFFFFFu;
    id.random = pfs_port_count();
    memcpy(id.serial, bad.serial, 8);
    memcpy(id.reserved, bad.reserved, 8);
    SET_ACTIVEBANK_TO_ZERO(pfs);
    do {
        ERRCK(pfs_select_bank(pfs, (uint8_t)j));
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, 0, temp));
        temp[0] = (uint8_t)(j | 0x80);
        for (i = 1; i < BLOCKSIZE; i++) temp[i] = (uint8_t)~temp[i];
        ERRCK(pfs_ram_write(pfs->queue, pfs->channel, 0, temp, 0));
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, 0, comp));
        for (i = 0; i < BLOCKSIZE; i++) if (comp[i] != temp[i]) break;
        if (i != BLOCKSIZE) break;
        if (j > 0) {
            ERRCK(pfs_select_bank(pfs, 0));
            ERRCK(pfs_ram_read(pfs->queue, pfs->channel, 0, temp));
            if (temp[0] != 0x80) break;
        }
        j++;
    } while (j < PFS_MAX_BANKS);
    SET_ACTIVEBANK_TO_ZERO(pfs);
    uint8_t mask = j > 0 ? 1 : 0;
    id.deviceid = (uint16_t)((bad.deviceid & (uint16_t)~1) | mask);
    id.banks = (uint8_t)j;
    id.version = bad.version;
    id.checksum = 0;
    id.inverted_checksum = 0;
    pfs_pack_id_encode(&id, newraw);
    pfs_id_checksum(newraw, &id.checksum, &id.inverted_checksum);
    pfs_pack_id_encode(&id, newraw);
    for (i = 0; i < 4; i++) ERRCK(pfs_ram_write(pfs->queue, pfs->channel, index[i], newraw, 1));
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, PFS_ID_0AREA, temp));
    if (memcmp(temp, newraw, BLOCKSIZE) != 0) return PFS_ERR_DEVICE;
    return 0;
}
/* ROM: 0x8000EFC0 __osCheckPackId (decomp __osCheckId): find a backup ID with a
 * good checksum and copy it over the others */
int32_t pfs_check_pack_id(OSPfs *pfs, uint8_t temp[32])
{
    static const uint16_t index[4] = { PFS_ID_0AREA, PFS_ID_1AREA, PFS_ID_2AREA, PFS_ID_3AREA };
    int32_t ret = 0;
    int i, j;
    uint16_t sum, isum;
    SET_ACTIVEBANK_TO_ZERO(pfs);
    for (i = 1; i < 4; i++) {
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, index[i], temp));
        pfs_id_checksum(temp, &sum, &isum);
        PfsPackId id;
        pfs_pack_id_decode(temp, &id);
        if (id.checksum == sum && id.inverted_checksum == isum) break;
    }
    if (i == 4) return PFS_ERR_ID_FATAL;
    for (j = 0; j < 4; j++)
        if (j != i) ERRCK(pfs_ram_write(pfs->queue, pfs->channel, index[j], temp, 1));
    return 0;
}
/* the OSPfs geometry from an ID (osPfsInitPak / __osGetId) */
static void pf_set_geometry(OSPfs *pfs, const PfsPackId *id, const uint8_t raw[32])
{
    memcpy(pfs->id, raw, BLOCKSIZE);
    pfs->version = id->version;
    uint8_t banks = id->banks;
    pfs->banks = banks;
    pfs->inode_start_page = 1 + DEF_DIR_PAGES + 2 * banks;
    pfs->dir_size = DEF_DIR_PAGES * PFS_BLOCKS_PER_PAGE;
    pfs->inode_table = 1 * PFS_BLOCKS_PER_PAGE;
    pfs->minode_table = (1 + banks) * PFS_BLOCKS_PER_PAGE;
    pfs->dir_table = (1 + banks) * PFS_BLOCKS_PER_PAGE + banks * PFS_BLOCKS_PER_PAGE;
}
/* the ID is valid when its checksum words match */
static int id_checksum_ok(const uint8_t raw[32])
{
    uint16_t sum, isum;
    PfsPackId id;
    pfs_id_checksum(raw, &sum, &isum);
    pfs_pack_id_decode(raw, &id);
    return id.checksum == sum && id.inverted_checksum == isum;
}
static uint16_t id_deviceid(const uint8_t raw[32])
{
    PfsPackId id;
    pfs_pack_id_decode(raw, &id);
    return id.deviceid;
}
/* ROM: 0x8000F124 __osGetId (decomp name: same): re-read the ID (repairing it) */
int32_t pfs_get_id(OSPfs *pfs)
{
    uint8_t temp[BLOCKSIZE], newid[BLOCKSIZE];
    const uint8_t *id = temp;
    int32_t ret;
    PfsPackId d;
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, PFS_ID_0AREA, temp));
    if (!id_checksum_ok(id)) {
        ret = pfs_check_pack_id(pfs, temp);
        if (ret == PFS_ERR_ID_FATAL) {
            ERRCK(pfs_repair_pack_id(pfs, id, newid));
            id = newid;
        } else if (ret != 0) {
            return ret;
        }
    }
    if ((id_deviceid(id) & 1) == 0) {
        ERRCK(pfs_repair_pack_id(pfs, id, newid));
        id = newid;
        if ((id_deviceid(id) & 1) == 0) return PFS_ERR_DEVICE;
    }
    pfs_pack_id_decode(id, &d);
    pf_set_geometry(pfs, &d, id);
    pfs->dir_size = 16;
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, PFS_LABEL_AREA, pfs->label));
    return 0;
}
/* ROM: 0x8000F2D0 __osCheckId (decomp osPfsReadWriteFile_pages): is it still the
 * same pak (ID block 1 against pfs->id) */
int32_t pfs_check_id(OSPfs *pfs)
{
    uint8_t block[BLOCKSIZE];
    int32_t ret;
    if (pfs->activebank != 0) {
        ret = pfs_select_bank(pfs, 0);
        if (ret == PFS_ERR_NEW_PACK) ret = pfs_select_bank(pfs, 0);
        if (ret != 0) return ret;
    }
    ret = pfs_ram_read(pfs->queue, pfs->channel, PFS_ID_0AREA, block);
    if (ret != 0) {
        if (ret != PFS_ERR_NEW_PACK) return ret;
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, PFS_ID_0AREA, block));
    }
    if (memcmp(pfs->id, block, BLOCKSIZE) != 0) return PFS_ERR_NEW_PACK;
    return 0;
}

/* ---- inodes ------------------------------------------------------------------- */
/* the inode table of `bank` as eight pak blocks read into / written from the table */
static int32_t inode_block_read(OSPfs *pfs, PfsInode *inode, int j, uint16_t block)
{
    uint8_t raw[BLOCKSIZE];
    inode_block_encode(inode, j, raw);                /* a failed read leaves the entry as it was */
    int32_t ret = pfs_ram_read(pfs->queue, pfs->channel, block, raw);
    inode_block_decode(raw, j, inode);
    return ret;
}
static int32_t inode_block_write(OSPfs *pfs, const PfsInode *inode, int j, uint16_t block)
{
    uint8_t raw[BLOCKSIZE];
    inode_block_encode(inode, j, raw);
    return pfs_ram_write(pfs->queue, pfs->channel, block, raw, 0);
}
/* ROM: 0x8000F3A4 __osPfsRWInode (decomp: no C; ROM words): the 256-byte inode
 * table of `bank` (and its mirror on write), checksum in byte 1, through the
 * one-bank cache */
int32_t pfs_rw_inode(OSPfs *pfs, PfsInode *inode, uint8_t flag, uint8_t bank)
{
    int32_t ret;
    int j;
    if (flag == PFS_READ && bank == icache.bank && pfs->channel == icache.channel) {
        *inode = icache.inode;
        return 0;
    }
    SET_ACTIVEBANK_TO_ZERO(pfs);
    int offset = bank > 0 ? 1 : pfs->inode_start_page;
    if (flag == PFS_WRITE) inode_set_sum(inode, inode_sum(inode, offset));
    for (j = 0; j < PFS_BLOCKS_PER_PAGE; j++) {
        if (flag == PFS_WRITE) {
            ret = inode_block_write(pfs, inode, j, (uint16_t)(pfs->inode_table + bank * PFS_BLOCKS_PER_PAGE + j));
            ret = inode_block_write(pfs, inode, j, (uint16_t)(pfs->minode_table + bank * PFS_BLOCKS_PER_PAGE + j));
        } else {
            ret = inode_block_read(pfs, inode, j, (uint16_t)(pfs->inode_table + bank * PFS_BLOCKS_PER_PAGE + j));
        }
        if (ret != 0) return ret;
    }
    if (flag == PFS_READ) {
        if (inode_sum(inode, offset) != inode_stored_sum(inode)) {
            for (j = 0; j < PFS_BLOCKS_PER_PAGE; j++)
                inode_block_read(pfs, inode, j, (uint16_t)(pfs->minode_table + bank * PFS_BLOCKS_PER_PAGE + j));
            if (inode_sum(inode, offset) != inode_stored_sum(inode)) return PFS_ERR_INCONSISTENT;
            for (j = 0; j < PFS_BLOCKS_PER_PAGE; j++)
                inode_block_write(pfs, inode, j, (uint16_t)(pfs->inode_table + bank * PFS_BLOCKS_PER_PAGE + j));
        }
    }
    icache.bank = bank;
    icache.inode = *inode;
    icache.channel = pfs->channel;
    return 0;
}

/* ---- initialisation --------------------------------------------------------------- */
/* ROM: 0x80009E18 __osPfsCheckRamArea (decomp __osTimerInterrupt): is block 0 RAM
 * (write 0..31, read back, restore) */
int32_t pfs_check_ram_area(OSPfs *pfs)
{
    uint8_t temp1[BLOCKSIZE], temp2[BLOCKSIZE], save[BLOCKSIZE];
    int32_t ret = 0;
    ERRCK(pfs_select_bank(pfs, 0));
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, 0, save));
    for (int i = 0; i < BLOCKSIZE; i++) temp1[i] = (uint8_t)i;
    ERRCK(pfs_ram_write(pfs->queue, pfs->channel, 0, temp1, 0));
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, 0, temp2));
    if (memcmp(temp1, temp2, BLOCKSIZE) != 0) return PFS_ERR_DEVICE;
    return pfs_ram_write(pfs->queue, pfs->channel, 0, save, 0);
}

/* ROM: 0x80009C10 osPfsInitPak (decomp name: same) */
static int32_t osPfsInitPak_run(OSMesgQueue *queue, OSPfs *pfs, int32_t channel)
{
    uint8_t temp[BLOCKSIZE], newid[BLOCKSIZE];
    const uint8_t *id;
    PfsPackId d;
    int32_t ret;
    pfs_port_si_access_get();
    ret = pfs_get_status(queue, channel);
    pfs_port_si_access_release();
    if (ret != 0) return ret;
    pfs->queue = queue;
    pfs->channel = channel;
    pfs->status = 0;
    ERRCK(pfs_check_ram_area(pfs));
    ERRCK(pfs_select_bank(pfs, 0));
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, PFS_ID_0AREA, temp));
    id = temp;
    if (!id_checksum_ok(id)) {
        ret = pfs_check_pack_id(pfs, temp);
        if (ret != 0) { pfs->status |= PFS_ID_BROKEN; return ret; }
    }
    if (!(id_deviceid(id) & 1)) {
        ret = pfs_repair_pack_id(pfs, id, newid);
        if (ret != 0) {
            if (ret == PFS_ERR_ID_FATAL) pfs->status |= PFS_ID_BROKEN;
            return ret;
        }
        id = newid;
        if (!(id_deviceid(id) & 1)) return PFS_ERR_DEVICE;
    }
    pfs_pack_id_decode(id, &d);
    pf_set_geometry(pfs, &d, id);
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, PFS_LABEL_AREA, pfs->label));
    ret = osPfsChecker_run(pfs);
    pfs->status |= PFS_INITIALIZED;
    return ret;
}

/* ROM: 0x8000A2F0 osPfsRepairId (decomp osMotorStop; ROM words): re-read / repair
 * the ID of an initialised (or ID-broken) pak */
static int32_t osPfsRepairId_run(OSPfs *pfs)
{
    int32_t ret = PFS_ERR_INVALID;
    if (pfs->status & (PFS_INITIALIZED | PFS_ID_BROKEN)) {
        ret = pfs_get_id(pfs);
        if (ret == 0) pfs->status &= ~PFS_ID_BROKEN;
    }
    return ret;
}

/* ---- Rumble Pak ------------------------------------------------------------------ */
/* ROM: 0x8000A088 _MakeMotorData (decomp __osMotorAccess): the write block for the
 * motor register (block 0x600 = address 0xC000) in channel's PIF buffer */
void pfs_make_motor_data(int32_t channel, uint8_t *mdata)
{
    uint8_t *ptr = mdata;
    for (int32_t i = 0; i < channel; i++) *ptr++ = 0;
    ptr[0] = 0xFF; ptr[1] = 0x23; ptr[2] = 1; ptr[3] = 3;
    ptr[4] = CONT_BLOCK_RUMBLE >> 3;
    ptr[5] = (uint8_t)(pfs_address_crc(CONT_BLOCK_RUMBLE) | (uint8_t)(CONT_BLOCK_RUMBLE << 5));
    memset(ptr + 6, 0, 32);       /* the ROM leaves its stack bytes here; __osMotorAccess fills them */
    ptr[0x26] = 0xFF;
    ptr[0x27] = 0xFE;
}
/* ROM: 0x8000A194 osMotorInit (decomp osMotorStart): is it a Rumble Pak (bank
 * register 0x8000 answers 0x80 after 0x80 was written, not 0xFE after 0xFE) */
static int32_t osMotorInit_run(OSMesgQueue *mq, OSPfs *pfs, int32_t channel)
{
    uint8_t block[BLOCKSIZE];
    int32_t ret;
    if (!channel_ok(channel)) return PFS_ERR_NOPACK;
    pfs->queue = mq;
    pfs->channel = channel;
    pfs->activebank = 0xFF;
    pfs->status = 0;
    ret = pfs_select_bank(pfs, 0xFE);
    if (ret == PFS_ERR_NEW_PACK) ret = pfs_select_bank(pfs, 0x80);
    if (ret != 0) return ret;
    ret = pfs_ram_read(mq, channel, CONT_BLOCK_DETECT, block);
    if (ret == PFS_ERR_NEW_PACK) ret = PFS_ERR_CONTRFAIL;
    if (ret != 0) return ret;
    if (block[31] == 0xFE) return PFS_ERR_DEVICE;
    ret = pfs_select_bank(pfs, 0x80);
    if (ret == PFS_ERR_NEW_PACK) ret = PFS_ERR_CONTRFAIL;
    if (ret != 0) return ret;
    ret = pfs_ram_read(mq, channel, CONT_BLOCK_DETECT, block);
    if (ret == PFS_ERR_NEW_PACK) ret = PFS_ERR_CONTRFAIL;
    if (ret != 0) return ret;
    if (block[31] != 0x80) return PFS_ERR_DEVICE;
    if (!(pfs->status & PFS_MOTOR_INITIALIZED)) pfs_make_motor_data(channel, pif_motor[channel]);
    pfs->status = PFS_MOTOR_INITIALIZED;
    return 0;
}
/* ROM: 0x80009F20 __osMotorAccess (decomp osMotorInit): osMotorStart (flag 1) /
 * osMotorStop (flag 0): 32 bytes of flag to the motor register */
static int32_t __osMotorAccess_run(OSPfs *pfs, int32_t flag)
{
    int32_t ret;
    int32_t channel = pfs->channel;
    if (!(pfs->status & PFS_MOTOR_INITIALIZED)) return PFS_ERR_INVALID;
    if (!channel_ok(channel)) return PFS_ERR_NOPACK;
    uint8_t *buf = pif_motor[channel];
    uint8_t *ptr = buf;
    pfs_port_si_access_get();
    put_be32(buf + PFS_PIF_STATUS, 1);
    ptr += channel;
    for (int i = 0; i < BLOCKSIZE; i++) ptr[6 + i] = (uint8_t)flag;
    pfs_port_set_last_cmd(0xFE);
    pfs_port_pif_write(PFS_PIF_MOTOR0 + channel, buf);
    pfs_port_queue_wait(pfs->queue);
    pfs_port_pif_read(PFS_PIF_MOTOR0 + channel, buf);
    pfs_port_queue_wait(pfs->queue);
    ret = ptr[2] & 0xC0;
    if (!ret) {
        if (!flag) { if (ptr[0x26] != 0) ret = PFS_ERR_CONTRFAIL; }
        else if (ptr[0x26] != 0xEB) ret = PFS_ERR_CONTRFAIL;
    }
    pfs_port_si_access_release();
    return ret;
}

/* ---- files ------------------------------------------------------------------------ */
/* ROM: 0x8000A350 osPfsFindFile (decomp osPfsAllocate) */
static int32_t osPfsFindFile_run(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name, int32_t *file_no)
{
    uint8_t raw[BLOCKSIZE];
    PfsDirEntry dir;
    int32_t ret = 0;
    if (!(pfs->status & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    ERRCK(pfs_check_id(pfs));
    for (int32_t j = 0; j < pfs->dir_size; j++) {
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + j), raw));
        ERRCK(pfs_get_status(pfs->queue, pfs->channel));
        dir_decode(raw, &dir);
        if (dir.company_code == company_code && dir.game_code == game_code) {
            int fail = 0;
            if (game_name != NULL && memcmp(dir.game_name, game_name, 16) != 0) fail = 1;
            if (ext_name != NULL && !fail && memcmp(dir.ext_name, ext_name, 4) != 0) fail = 1;
            if (!fail) { *file_no = j; return ret; }
        }
    }
    *file_no = -1;
    return PFS_ERR_INVALID;
}

/* ROM: 0x8000A520 osPfsFileState (decomp osPfsDeleteFile) */
static int32_t osPfsFileState_run(OSPfs *pfs, int32_t file_no, OSPfsState *state)
{
    PfsInode inode = { { 0 } };
    uint8_t raw[BLOCKSIZE];
    PfsDirEntry dir;
    int32_t ret;
    if (file_no >= pfs->dir_size || file_no < 0) return PFS_ERR_INVALID;
    if (!(pfs->status & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    ERRCK(pfs_check_id(pfs));
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + file_no), raw));
    dir_decode(raw, &dir);
    if (dir.company_code == 0 || dir.game_code == 0) return PFS_ERR_INVALID;
    int pages = 0;
    uint16_t next = dir.start_page;
    uint8_t bank = 0xFF;
    for (;;) {
        if (next < (uint32_t)pfs->inode_start_page) break;
        if (IBANK(next) != bank) {
            bank = IBANK(next);
            ERRCK(pfs_rw_inode(pfs, &inode, PFS_READ, bank));
        }
        pages++;
        next = PAGE(&inode, IPG(next));
    }
    if (next != PFS_EOF) return PFS_ERR_INCONSISTENT;
    state->file_size = (uint32_t)(pages * PFS_BLOCKS_PER_PAGE * BLOCKSIZE);
    state->company_code = dir.company_code;
    state->game_code = dir.game_code;
    memcpy(state->game_name, dir.game_name, 16);
    memcpy(state->ext_name, dir.ext_name, 4);
    return pfs_get_status(pfs->queue, pfs->channel);
}

/* ROM: 0x8000A8D8 __osPfsReleasePages (decomp osPfsFindFile): free the chain from
 * start_page in this bank's inode; *last_page = the link out of the bank */
int32_t pfs_release_pages(OSPfs *pfs, PfsInode *inode, uint8_t start_page, uint8_t bank, uint16_t *last_page)
{
    uint16_t next = (uint16_t)((bank << 8) + start_page), old;
    do {
        old = next;
        next = PAGE(inode, IPG(next));
        PAGE(inode, IPG(old)) = PFS_PAGE_NOT_USED;
    } while (next >= (uint32_t)pfs->inode_start_page && IBANK(next) == bank);
    *last_page = next;
    return 0;
}

/* ROM: 0x8000A700 osPfsDeleteFile (decomp osPfsRename) */
static int32_t osPfsDeleteFile_run(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name)
{
    PfsInode inode = { { 0 } };
    uint8_t raw[BLOCKSIZE];
    PfsDirEntry dir;
    int32_t file_no = 0;
    int32_t ret;
    uint16_t last_page;
    if (company_code == 0 || game_code == 0) return PFS_ERR_INVALID;
    ERRCK(osPfsFindFile_run(pfs, company_code, game_code, game_name, ext_name, &file_no));
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + file_no), raw));
    dir_decode(raw, &dir);
    uint8_t startpage = IPG(dir.start_page);
    uint8_t bank;
    for (bank = IBANK(dir.start_page); bank < pfs->banks;) {
        ERRCK(pfs_rw_inode(pfs, &inode, PFS_READ, bank));
        ERRCK(pfs_release_pages(pfs, &inode, startpage, bank, &last_page));
        ERRCK(pfs_rw_inode(pfs, &inode, PFS_WRITE, bank));
        if (last_page == PFS_EOF) break;
        bank = IBANK(last_page);
        startpage = IPG(last_page);
    }
    if (bank >= pfs->banks) return PFS_ERR_INCONSISTENT;
    memset(raw, 0, BLOCKSIZE);
    return pfs_ram_write(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + file_no), raw, 0);
}

/* ROM: 0x8000B240 osPfsFreeBlocks (decomp name: same) */
static int32_t osPfsFreeBlocks_run(OSPfs *pfs, int32_t *bytes_not_used)
{
    PfsInode inode = { { 0 } };
    int32_t ret = 0;
    int pages = 0;
    if (!(pfs->status & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    ERRCK(pfs_check_id(pfs));
    for (uint8_t bank = 0; bank < pfs->banks; bank++) {
        ERRCK(pfs_rw_inode(pfs, &inode, PFS_READ, bank));
        int offset = bank > 0 ? 1 : pfs->inode_start_page;
        for (int j = offset; j < PFS_INODE_PAGES; j++) if (inode.page[j] == PFS_PAGE_NOT_USED) pages++;
    }
    *bytes_not_used = pages * PFS_BLOCKS_PER_PAGE * BLOCKSIZE;
    return 0;
}

/* ROM: 0x8000ACA4 __osPfsDeclearPage (decomp name: same): claim free pages of one bank */
int32_t pfs_declear_page(OSPfs *pfs, PfsInode *inode, int32_t file_size_in_pages, int32_t *first_page, uint8_t bank,
                         int32_t *decleared, int32_t *last_page)
{
    int j, spage, old_page;
    int offset = bank > 0 ? 1 : pfs->inode_start_page;
    for (j = offset; j < PFS_INODE_PAGES; j++) if (inode->page[j] == PFS_PAGE_NOT_USED) break;
    if (j == PFS_INODE_PAGES) { *first_page = -1; return 0; }
    spage = j;
    *decleared = 1;
    old_page = j;
    j++;
    while (file_size_in_pages > *decleared && j < PFS_INODE_PAGES) {
        if (inode->page[j] == PFS_PAGE_NOT_USED) {
            PAGE(inode, old_page) = MKIP(bank, j);
            old_page = j;
            (*decleared)++;
        }
        j++;
    }
    *first_page = spage;
    if (j == PFS_INODE_PAGES && file_size_in_pages > *decleared) {
        *last_page = old_page;
    } else {
        PAGE(inode, old_page) = PFS_EOF;
        *last_page = 0;
    }
    return 0;
}

/* ROM: 0x8000A970 osPfsAllocateFile (decomp osPfsReadWriteFile) */
static int32_t osPfsAllocateFile_run(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name,
                          int32_t file_size_in_bytes, int32_t *file_no)
{
    PfsInode inode = { { 0 } }, backup_inode = { { 0 } };
    uint8_t raw[BLOCKSIZE];
    PfsDirEntry dir;
    int32_t bytes = 0;
    int start_page = 0, decleared = 0, last_page = 0, old_last_page = 0, firsttime = 0;
    uint8_t bank, old_bank = 0;
    uint16_t fpage = 0;
    int32_t ret = 0;
    if (company_code == 0 || game_code == 0) return PFS_ERR_INVALID;
    int file_size_in_pages = (file_size_in_bytes + BLOCKSIZE * PFS_BLOCKS_PER_PAGE - 1) / (BLOCKSIZE * PFS_BLOCKS_PER_PAGE);
    if ((ret = osPfsFindFile_run(pfs, company_code, game_code, game_name, ext_name, file_no)) != 0 && ret != PFS_ERR_INVALID) return ret;
    if (*file_no != -1) return PFS_ERR_EXIST;
    ret = osPfsFreeBlocks(pfs, &bytes);               /* the ROM ignores the result */
    if (file_size_in_bytes > bytes) return PFS_DATA_FULL;
    if (file_size_in_pages == 0) return PFS_ERR_INVALID;
    if ((ret = osPfsFindFile_run(pfs, 0, 0, NULL, NULL, file_no)) != 0 && ret != PFS_ERR_INVALID) return ret;
    if (*file_no == -1) return PFS_DIR_FULL;
    for (bank = 0; bank < pfs->banks; bank++) {
        ERRCK(pfs_rw_inode(pfs, &inode, PFS_READ, bank));
        ERRCK(pfs_declear_page(pfs, &inode, file_size_in_pages, &start_page, bank, &decleared, &last_page));
        if (start_page != -1) {
            if (firsttime == 0) {
                fpage = MKIP(bank, start_page);
            } else {
                PAGE(&backup_inode, old_last_page) = MKIP(bank, start_page);
                ERRCK(pfs_rw_inode(pfs, &backup_inode, PFS_WRITE, old_bank));
            }
            if (file_size_in_pages > decleared) {
                backup_inode = inode;
                old_last_page = last_page;
                old_bank = bank;
                file_size_in_pages -= decleared;
                firsttime++;
            } else {
                file_size_in_pages = 0;
                ERRCK(pfs_rw_inode(pfs, &inode, PFS_WRITE, bank));
                break;
            }
        }
    }
    if (file_size_in_pages > 0 || start_page == -1) return PFS_ERR_INCONSISTENT;
    memset(&dir, 0, sizeof dir);
    dir.start_page = fpage;
    dir.company_code = company_code;
    dir.game_code = game_code;
    if (game_name != NULL) memcpy(dir.game_name, game_name, 16);
    if (ext_name != NULL) memcpy(dir.ext_name, ext_name, 4);
    /* status / reserved: the ROM writes its frame bytes there; cleared here */
    dir_encode(&dir, raw);
    return pfs_ram_write(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + *file_no), raw, 0);
}

/* ROM: 0x8000ADF0 __osPfsGetNextPage (decomp osPfsGetFileStat) */
int32_t pfs_get_next_page(OSPfs *pfs, uint8_t *bank, PfsInode *inode, uint16_t *page)
{
    int32_t ret;
    if (IBANK(*page) != *bank) {
        *bank = IBANK(*page);
        ERRCK(pfs_rw_inode(pfs, inode, PFS_READ, *bank));
    }
    *page = PAGE(inode, IPG(*page));
    if (!check_ipage(pfs, *page)) {
        if (*page == PFS_EOF) return PFS_ERR_INVALID;
        return PFS_ERR_INCONSISTENT;
    }
    return 0;
}

/* ROM: 0x8000AEC4 osPfsReadWriteFile (decomp osPfsGetFileSize) */
static int32_t osPfsReadWriteFile_run(OSPfs *pfs, int32_t file_no, uint8_t flag, int32_t offset, int32_t size_in_bytes, uint8_t *data_buffer)
{
    PfsInode inode = { { 0 } };
    uint8_t raw[BLOCKSIZE];
    PfsDirEntry dir;
    int32_t ret;
    if (file_no >= pfs->dir_size || file_no < 0) return PFS_ERR_INVALID;
    if (size_in_bytes <= 0 || size_in_bytes % BLOCKSIZE != 0) return PFS_ERR_INVALID;
    if (offset < 0 || offset % BLOCKSIZE != 0) return PFS_ERR_INVALID;
    if (!(pfs->status & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    if (pfs_check_id(pfs) == PFS_ERR_NEW_PACK) return PFS_ERR_NEW_PACK;
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pfs_ram_read(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + file_no), raw));
    dir_decode(raw, &dir);
    if (dir.company_code == 0 || dir.game_code == 0) return PFS_ERR_INVALID;
    uint16_t cur_page = dir.start_page;
    if (!check_ipage(pfs, cur_page)) {
        if (cur_page == PFS_EOF) return PFS_ERR_INVALID;
        return PFS_ERR_INCONSISTENT;
    }
    if (flag == PFS_READ && (dir.status & DIR_STATUS_OCCUPIED) == 0) return PFS_ERR_BAD_DATA;
    uint8_t bank = 0xFF;
    int cur_block = offset / BLOCKSIZE;
    while (cur_block >= PFS_BLOCKS_PER_PAGE) {
        ERRCK(pfs_get_next_page(pfs, &bank, &inode, &cur_page));
        cur_block -= PFS_BLOCKS_PER_PAGE;
    }
    int siz_block = size_in_bytes / BLOCKSIZE;
    uint8_t *buffer = data_buffer;
    while (siz_block > 0) {
        if (cur_block == PFS_BLOCKS_PER_PAGE) {
            ERRCK(pfs_get_next_page(pfs, &bank, &inode, &cur_page));
            cur_block = 0;
        }
        if (pfs->activebank != IBANK(cur_page)) ERRCK(pfs_select_bank(pfs, IBANK(cur_page)));
        uint16_t blockno = (uint16_t)(IPG(cur_page) * PFS_BLOCKS_PER_PAGE + cur_block);
        if (flag == PFS_READ) ret = pfs_ram_read(pfs->queue, pfs->channel, blockno, buffer);
        else ret = pfs_ram_write(pfs->queue, pfs->channel, blockno, buffer, 0);
        if (ret != 0) return ret;
        buffer += BLOCKSIZE;
        cur_block++;
        siz_block--;
    }
    if (flag == PFS_WRITE && (dir.status & DIR_STATUS_OCCUPIED) == 0) {
        dir.status = (uint8_t)(dir.status | DIR_STATUS_OCCUPIED);
        dir_encode(&dir, raw);
        SET_ACTIVEBANK_TO_ZERO(pfs);
        ERRCK(pfs_ram_write(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + file_no), raw, 0));
    }
    return pfs_get_status(pfs->queue, pfs->channel);
}

/* ---- the checker -------------------------------------------------------------------- */
/* ROM: 0x8000B918 corrupted_init (decomp __osPfsCheckPages) */
int32_t pfs_corrupted_init(OSPfs *pfs, PfsInodeCache *cache)
{
    PfsInode tmp_inode = { { 0 } };
    int32_t ret;
    memset(cache->map, 0, sizeof cache->map);
    cache->bank = 0xFF;
    for (uint8_t bank = 0; bank < pfs->banks; bank++) {
        int offset = bank > 0 ? 1 : pfs->inode_start_page;
        ret = pfs_rw_inode(pfs, &tmp_inode, PFS_READ, bank);
        if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
        for (int i = offset; i < PFS_INODE_PAGES; i++) {
            uint16_t tp = tmp_inode.page[i];
            if (tp >= (uint32_t)pfs->inode_start_page && IBANK(tp) != bank) {
                int n = (IPG(tp) & 0x7F) / 4 + (IBANK(tp) % 8) * BLOCKSIZE;
                cache->map[n] = (uint8_t)(cache->map[n] | (1 << (bank % 8)));
            }
        }
    }
    return 0;
}
/* ROM: 0x8000BBF0 corrupted (decomp __osPfsPageCheck): how often fpage is linked
 * (0 / 1), NEW_PACK if twice */
int32_t pfs_corrupted(OSPfs *pfs, uint16_t fpage, PfsInodeCache *cache)
{
    int hit = 0;
    int32_t ret = 0;
    int n = ((IPG(fpage) / 4) + (IBANK(fpage) % 8) * BLOCKSIZE) & 0xFF;
    for (uint8_t bank = 0; bank < pfs->banks; bank++) {
        int offset = bank > 0 ? 1 : pfs->inode_start_page;
        if (bank == IBANK(fpage) || (cache->map[n] & (1 << (bank % 8)))) {
            if (bank != cache->bank) {
                ret = pfs_rw_inode(pfs, &cache->inode, PFS_READ, bank);
                if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
                cache->bank = bank;
            }
            for (int j = offset; hit < 2 && j < PFS_INODE_PAGES; j++) if (cache->inode.page[j] == fpage) hit++;
            if (hit >= 2) return PFS_ERR_NEW_PACK;
        }
    }
    return hit;
}
/* ROM: 0x8000B3E0 osPfsChecker (decomp name: same): drop directory entries with a
 * broken chain, rebuild the inode tables from the surviving chains */
static int32_t osPfsChecker_run(OSPfs *pfs)
{
    PfsInode checked_inode = { { 0 } }, tmp_inode = { { 0 } };
    PfsInodeCache cache;
    uint8_t raw[BLOCKSIZE];
    PfsDirEntry dir;
    uint16_t file_next[PFS_MAX_DIR];
    int32_t ret, cc = 0, cl;
    int j, fixed = 0, offset;
    uint8_t bank, oldbank = 254;
    uint16_t next_page = 0;
    int32_t dir_size = pfs->dir_size < PFS_MAX_DIR ? pfs->dir_size : PFS_MAX_DIR;
    memset(&cache, 0, sizeof cache);
    ret = pfs_check_id(pfs);
    if (ret == PFS_ERR_NEW_PACK) ret = pfs_get_id(pfs);
    if (ret != 0) return ret;
    ERRCK(pfs_corrupted_init(pfs, &cache));
    for (j = 0; j < dir_size; j++) {
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + j), raw));
        dir_decode(raw, &dir);
        if (dir.company_code != 0 || dir.game_code != 0) {
            if (dir.company_code == 0 || dir.game_code == 0) {
                cc = -1;
            } else {
                next_page = dir.start_page;
                cl = cc = 0;
                bank = 255;
                while (check_ipage(pfs, next_page)) {
                    if (bank != IBANK(next_page)) {
                        bank = IBANK(next_page);
                        if (oldbank != bank) {
                            ret = pfs_rw_inode(pfs, &tmp_inode, PFS_READ, bank);
                            oldbank = bank;
                        }
                        if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
                    }
                    if ((cc = pfs_corrupted(pfs, next_page, &cache) - cl) != 0) break;
                    cl = 1;
                    next_page = PAGE(&tmp_inode, IPG(next_page));
                }
            }
            if (cc != 0 || next_page != PFS_EOF) {
                memset(raw, 0, BLOCKSIZE);
                SET_ACTIVEBANK_TO_ZERO(pfs);
                ERRCK(pfs_ram_write(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + j), raw, 0));
                fixed++;
            }
        }
    }
    for (j = 0; j < dir_size; j++) {
        ERRCK(pfs_ram_read(pfs->queue, pfs->channel, (uint16_t)(pfs->dir_table + j), raw));
        dir_decode(raw, &dir);
        if (dir.company_code != 0 && dir.game_code != 0 && dir.start_page >= (uint16_t)pfs->inode_start_page)
            file_next[j] = dir.start_page;
        else
            file_next[j] = 0;
    }
    for (bank = 0; bank < pfs->banks; bank++) {
        ret = pfs_rw_inode(pfs, &tmp_inode, PFS_READ, bank);
        if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
        offset = bank > 0 ? 1 : pfs->inode_start_page;
        for (j = 0; j < offset; j++) checked_inode.page[j] = tmp_inode.page[j];
        for (; j < PFS_INODE_PAGES; j++) checked_inode.page[j] = PFS_PAGE_NOT_USED;
        for (j = 0; j < dir_size; j++) {
            for (;;) {
                uint16_t fn = file_next[j];
                if (!(IBANK(fn) == bank && fn >= (uint16_t)pfs->inode_start_page)) break;
                uint8_t pp = IPG(fn);
                uint16_t v = PAGE(&tmp_inode, pp);
                PAGE(&checked_inode, pp) = v;
                file_next[j] = v;
            }
        }
        ERRCK(pfs_rw_inode(pfs, &checked_inode, PFS_WRITE, bank));
    }
    if (fixed) pfs->status |= PFS_CORRUPTED;
    else pfs->status &= ~PFS_CORRUPTED;
    return 0;
}

/* ---- the entry points the game calls, traced (BOOT_PFS_TRACE=1: one stderr line per call, boot_pfs_rom.c) ---- */
int32_t osPfsInitPak(OSMesgQueue *queue, OSPfs *pfs, int32_t channel)
{
    return pfs_trace("osPfsInitPak", osPfsInitPak_run(queue, pfs, channel));
}

int32_t osPfsRepairId(OSPfs *pfs)
{
    return pfs_trace("osPfsRepairId", osPfsRepairId_run(pfs));
}

int32_t osMotorInit(OSMesgQueue *mq, OSPfs *pfs, int32_t channel)
{
    return pfs_trace("osMotorInit", osMotorInit_run(mq, pfs, channel));
}

int32_t __osMotorAccess(OSPfs *pfs, int32_t flag)
{
    return pfs_trace("__osMotorAccess", __osMotorAccess_run(pfs, flag));
}

int32_t osPfsFindFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name, int32_t *file_no)
{
    return pfs_trace("osPfsFindFile", osPfsFindFile_run(pfs, company_code, game_code, game_name, ext_name, file_no));
}

int32_t osPfsFileState(OSPfs *pfs, int32_t file_no, OSPfsState *state)
{
    return pfs_trace("osPfsFileState", osPfsFileState_run(pfs, file_no, state));
}

int32_t osPfsDeleteFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name)
{
    return pfs_trace("osPfsDeleteFile", osPfsDeleteFile_run(pfs, company_code, game_code, game_name, ext_name));
}

int32_t osPfsFreeBlocks(OSPfs *pfs, int32_t *bytes_not_used)
{
    return pfs_trace("osPfsFreeBlocks", osPfsFreeBlocks_run(pfs, bytes_not_used));
}

int32_t osPfsAllocateFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name, int32_t file_size_in_bytes, int32_t *file_no)
{
    return pfs_trace("osPfsAllocateFile", osPfsAllocateFile_run(pfs, company_code, game_code, game_name, ext_name, file_size_in_bytes, file_no));
}

int32_t osPfsReadWriteFile(OSPfs *pfs, int32_t file_no, uint8_t flag, int32_t offset, int32_t size_in_bytes, uint8_t *data_buffer)
{
    return pfs_trace("osPfsReadWriteFile", osPfsReadWriteFile_run(pfs, file_no, flag, offset, size_in_bytes, data_buffer));
}

int32_t osPfsChecker(OSPfs *pfs)
{
    return pfs_trace("osPfsChecker", osPfsChecker_run(pfs));
}
