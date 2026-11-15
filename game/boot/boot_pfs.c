/* gamecore/boot/boot_pfs.c — libultra's Controller Pak file system and Rumble
 * Pak code of the ROM, hand-ported from the decomp's byte-matched C
 * (SFRush2049-decomp/src/rom/lib_a810 .. lib_f700, full-ROM SHA-1 gate) and,
 * where the decomp has no C, from the ROM words (__osPfsRWInode,
 * __osContRamWrite, the two CRCs, osPfsRepairId; docs/111). The ROM's symbol
 * names are partly wrong for this library: each function below carries its
 * real libultra identity, then the ROM address and the decomp's name.
 *
 * Everything runs on the RDRAM mirror (OSPfs, directory entries, inode tables,
 * the game's buffers), the way the ROM does; the hardware is reached only
 * through the SI calls of the boot lane: __osSiGetAccess / __osSiRelAccess
 * (boot_libultra.c), __osSiRawStartDma + osRecvMesg on the caller's SI queue
 * (boot_os.c, which runs the joybus block on its PIF model and the accessory
 * of boot_pak.c). So the game's own sequence of pak commands, CRCs and retries
 * is what the accessory sees.
 *
 * Mirror data (lui/addiu pairs in the ROM code): __osPfsPifRam 0x80037F60
 * (64 bytes, pifstatus word +0x3C), __osContLastCmd 0x80037AE0 (shared with
 * the controller code of boot_libultra.c: a pak command makes the next
 * osContStartReadData rebuild its block), __osPfsLastChannel 0x8003C4C0,
 * the inode cache 0x80037CB0 (256 bytes) with its channel 0x8003C4D0 and bank
 * 0x8003C4D4, __osMotorPifBuf 0x80037B30 (4 x 64 bytes).
 *
 * Local buffers (temp blocks, directory entries, inodes) live in a frame on
 * the thread's shadow stack, as in the ROM, so every buffer is a mirror
 * address and one helper set serves the game's buffers and the locals.
 * Frame layouts are not the ROM's (these are PLATFORM functions: REPLACED,
 * docs/056 sec. 9, never compared word for word); every value the game can
 * read (returns, OSPfs, the game's buffers, the pak contents) is.
 *
 * OSPfs: status +0, queue +4, channel +8, id[32] +0xC, label[32] +0x2C,
 * version +0x4C, dir_size +0x50, inode_table +0x54, minode_table +0x58,
 * dir_table +0x5C, inode_start_page +0x60, banks (u8) +0x64, activebank (u8) +0x65.
 * __OSDir (32): game_code +0, company_code (u16) +4, start_page (u16) +6,
 * status +8, reserved +9, data_sum (u16) +0xA, ext_name[4] +0xC, game_name[16] +0x10.
 * OSPfsState: file_size +0, game_code +4, company_code (u16) +8, ext_name[4] +0xA,
 * game_name[16] +0xE. __OSInodeUnit: u16, bank = high byte, page = low byte.
 * __OSPackId (32): repaired +0, random +4, serial_mid +8, serial_low +0x10,
 * deviceid (u16) +0x18, banks +0x1A, version +0x1B, checksum +0x1C, inverted +0x1E. */
#include "boot.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define PFSBUF    0x80037F60u
#define LASTCMD   0x80037AE0u
#define LASTCH    0x8003C4C0u
#define ICACHE    0x80037CB0u
#define ICACHE_CH 0x8003C4D0u
#define ICACHE_BK 0x8003C4D4u
#define MOTORBUF  0x80037B30u

/* libultra constants (PR/os_pfs.h, os_cont.h) */
enum {
    PFS_ERR_NOPACK = 1, PFS_ERR_NEW_PACK = 2, PFS_ERR_INCONSISTENT = 3, PFS_ERR_CONTRFAIL = 4,
    PFS_ERR_INVALID = 5, PFS_ERR_BAD_DATA = 6, PFS_DATA_FULL = 7, PFS_DIR_FULL = 8, PFS_ERR_EXIST = 9,
    PFS_ERR_ID_FATAL = 10, PFS_ERR_DEVICE = 11
};
enum { PFS_INITIALIZED = 1, PFS_CORRUPTED = 2, PFS_ID_BROKEN = 4, PFS_MOTOR_INITIALIZED = 8 };
enum { PFS_READ = 0, PFS_WRITE = 1 };
enum { PFS_EOF = 1, PFS_PAGE_NOT_USED = 3, BLOCKSIZE = 32, PFS_ONE_PAGE = 8, PFS_MAX_BANKS = 62 };
enum { PFS_ID_0AREA = 1, PFS_ID_1AREA = 3, PFS_ID_2AREA = 4, PFS_ID_3AREA = 6, PFS_LABEL_AREA = 7, DEF_DIR_PAGES = 2 };
enum { CONT_BLOCK_DETECT = 0x400, CONT_BLOCK_RUMBLE = 0x600, DIR_STATUS_OCCUPIED = 2 };
enum { CONT_CARD_ON = 1, CONT_CARD_PULL = 2, CONT_ADDR_CRC_ER = 4 };

/* OSPfs fields */
#define P_STATUS(p)    pp_ld_s32((p) + 0x00)
#define P_QUEUE(p)     pp_ld_u32((p) + 0x04)
#define P_CHANNEL(p)   pp_ld_s32((p) + 0x08)
#define P_DIRSIZE(p)   pp_ld_s32((p) + 0x50)
#define P_INODE(p)     pp_ld_s32((p) + 0x54)
#define P_MINODE(p)    pp_ld_s32((p) + 0x58)
#define P_DIRTAB(p)    pp_ld_s32((p) + 0x5C)
#define P_ISTART(p)    pp_ld_s32((p) + 0x60)
#define P_BANKS(p)     pp_ld_u8((p) + 0x64)
#define P_ACTBANK(p)   pp_ld_u8((p) + 0x65)
/* __OSInode entry j */
#define IPAGE(ino, j)  pp_ld_u16((ino) + 2u * (u32)(j))
#define SET_IPAGE(ino, j, v) pp_st_u16((ino) + 2u * (u32)(j), (u16)(v))
#define IBANK(u)       ((u8)((u) >> 8))
#define IPG(u)         ((u8)(u))
#define MKIP(b, pg)    ((u16)(((b) << 8) | ((pg) & 0xFF)))

#define ERRCK(e) do { ret = (e); if (ret != 0) return ret; } while (0)
#define SET_ACTIVEBANK_TO_ZERO(pfs) do { if (P_ACTBANK(pfs) != 0) ERRCK(pf_select_bank(pfs, 0)); } while (0)

static void m_copy(u32 src, u32 dst, u32 n) { for (u32 i = 0; i < n; i++) pp_st_u8(dst + i, pp_ld_u8(src + i)); }
static void m_zero(u32 dst, u32 n) { for (u32 i = 0; i < n; i++) pp_st_u8(dst + i, 0); }
static int  m_cmp(u32 a, u32 b, u32 n) { for (u32 i = 0; i < n; i++) if (pp_ld_u8(a + i) != pp_ld_u8(b + i)) return 1; return 0; }

static int check_ipage(u32 pfs, u16 ip)    /* CHECK_IPAGE */
{
    return ip >= (u32)P_ISTART(pfs) && IBANK(ip) < P_BANKS(pfs) && IPG(ip) >= 1 && IPG(ip) < 0x80;
}

/* ---- the joybus layer --------------------------------------------------------- */
/* __osContAddressCrc 0x8000F9F0 (decomp name: same): the 5-bit CRC of block
 * address bits 10..0, then five zero bits (polynomial 0x15) */
static u8 pf_addr_crc(u16 addr)
{
    u32 crc = 0;
    for (u32 m = 0x400; m; m >>= 1) {
        u32 t = crc << 1;
        if (addr & m) crc = (t & 0x20) ? (t ^ 0x14) : (t + 1);
        else crc = (t & 0x20) ? (t ^ 0x15) : t;
    }
    for (int i = 0; i < 5; i++) { u32 t = crc << 1; crc = (t & 0x20) ? (t ^ 0x15) : t; }
    return (u8)(crc & 0x1F);
}
/* __osContDataCrc 0x8000FAC0 (decomp name: same): CRC-8 (0x85) of 32 bytes;
 * the accessory computes the same (boot_pak_crc) */
static u8 pf_data_crc(u32 data)
{
    u8 b[32];
    for (int i = 0; i < 32; i++) b[i] = pp_ld_u8(data + (u32)i);
    return boot_pak_crc(b);
}

static void si_cycle(u32 mq, u32 buf, u32 dummy)
{
    CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(1), A(buf));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(dummy), A(1));
    CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(0), A(buf));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(dummy), A(1));
}

/* __osPfsRequestOneChannel 0x8000E6F0 (decomp __osContBuildRequest): a status
 * request {01 03 cmd FF FF FF} for `channel` only (channel zero bytes before) */
static void pf_request_one(s32 channel, u8 cmd)
{
    pp_st_u8(LASTCMD, 0xFE);
    pp_st_u32(PFSBUF + 0x3C, 1);
    u32 p = PFSBUF;
    for (s32 i = 0; i < channel; i++) pp_st_u8(p++, 0);
    const u8 f[6] = { 1, 3, cmd, 0xFF, 0xFF, 0xFF };
    for (int k = 0; k < 6; k++) pp_st_u8(p + (u32)k, f[k]);
    pp_st_u8(p + 6, 0xFE);
}
/* __osPfsGetOneChannelData 0x8000E7B4 (decomp __osContParseResponse) -> OSContStatus
 * {u16 type; u8 status; u8 errno} at `data` */
static void pf_get_one(s32 channel, u32 data)
{
    u32 p = PFSBUF + (u32)(channel > 0 ? channel : 0);
    u8 err = (u8)((pp_ld_u8(p + 1) & 0xC0) >> 4);
    pp_st_u8(data + 3, err);
    if (err != 0) return;
    pp_st_u16(data, (u16)(pp_ld_u8(p + 4) << 8 | pp_ld_u8(p + 3)));
    pp_st_u8(data + 2, pp_ld_u8(p + 5));
}
/* __osPfsGetStatus 0x8000E620 (decomp osContStartReadData): is a pak in
 * `channel`, and is it the same one. Invalidates the inode cache. */
static s32 pf_get_status(u32 mq, s32 channel)
{
    PP_FRAME(fp, 0x10);
    u32 data = fp, dummy = fp + 8;
    s32 ret = 0;
    pp_st_u8(ICACHE_BK, 0xFA);
    pf_request_one(channel, 0);
    si_cycle(mq, PFSBUF, dummy);
    pf_get_one(channel, data);
    u8 st = pp_ld_u8(data + 2), err = pp_ld_u8(data + 3);
    if ((st & CONT_CARD_ON) && (st & CONT_CARD_PULL)) return PFS_ERR_NEW_PACK;
    if (err != 0 || !(st & CONT_CARD_ON)) return PFS_ERR_NOPACK;
    if (st & CONT_ADDR_CRC_ER) return PFS_ERR_CONTRFAIL;
    return ret;
}

/* __osContRamRead 0x8000E8D0 (decomp name: same): one 32-byte block, up to
 * three tries on a data CRC error */
static s32 pf_ram_read(u32 mq, s32 channel, u16 address, u32 buffer)
{
    s32 ret = 0, retry = 2;
    CV(0x8000E5B0u, "", "__osSiGetAccess", 0);
    do {
        u32 ptr = PFSBUF;
        if (pp_ld_u8(LASTCMD) != 2 || pp_ld_s32(LASTCH) != channel) {
            pp_st_u8(LASTCMD, 2);
            pp_st_s32(LASTCH, channel);
            for (s32 i = 0; i < channel; i++) pp_st_u8(ptr++, 0);
            pp_st_u32(PFSBUF + 0x3C, 1);
            pp_st_u8(ptr + 0, 0xFF); pp_st_u8(ptr + 1, 3); pp_st_u8(ptr + 2, 0x21); pp_st_u8(ptr + 3, 2);
            pp_st_u8(ptr + 0x26, 0xFF);
            pp_st_u8(ptr + 0x27, 0xFE);
        } else {
            ptr += (u32)channel;
        }
        pp_st_u8(ptr + 4, (u8)(address >> 3));
        pp_st_u8(ptr + 5, (u8)((address << 5) | pf_addr_crc(address)));
        si_cycle(mq, PFSBUF, 0);
        ret = (pp_ld_u8(ptr + 2) & 0xC0) >> 4;
        if (!ret) {
            if (pf_data_crc(ptr + 6) != pp_ld_u8(ptr + 0x26)) {
                ret = pf_get_status(mq, channel);
                if (ret) break;
                ret = PFS_ERR_CONTRFAIL;
            } else {
                m_copy(ptr + 6, buffer, BLOCKSIZE);
            }
        } else {
            ret = PFS_ERR_NOPACK;
        }
    } while (ret == PFS_ERR_CONTRFAIL && retry-- >= 0);
    CV(0x8000E5F4u, "", "__osSiRelAccess", 0);
    return ret;
}

/* __osContRamWrite 0x8000F680 (decomp: no C; ROM words): one 32-byte block;
 * the ID / label area (blocks 1..6) only with force (block 0, the bank test
 * area, always) */
static s32 pf_ram_write(u32 mq, s32 channel, u16 address, u32 buffer, s32 force)
{
    s32 ret = 0, retry = 2;
    if (force != 1 && address < PFS_LABEL_AREA && address != 0) return 0;
    CV(0x8000E5B0u, "", "__osSiGetAccess", 0);
    do {
        u32 ptr = PFSBUF;
        if (pp_ld_u8(LASTCMD) != 3 || pp_ld_s32(LASTCH) != channel) {
            pp_st_u8(LASTCMD, 3);
            pp_st_s32(LASTCH, channel);
            for (s32 i = 0; i < channel; i++) pp_st_u8(ptr++, 0);
            pp_st_u32(PFSBUF + 0x3C, 1);
            pp_st_u8(ptr + 0, 0xFF); pp_st_u8(ptr + 1, 0x23); pp_st_u8(ptr + 2, 1); pp_st_u8(ptr + 3, 3);
            pp_st_u8(ptr + 0x26, 0xFF);
            pp_st_u8(ptr + 0x27, 0xFE);
        } else {
            ptr += (u32)channel;
        }
        pp_st_u8(ptr + 4, (u8)(address >> 3));
        pp_st_u8(ptr + 5, (u8)((address << 5) | pf_addr_crc(address)));
        m_copy(buffer, ptr + 6, BLOCKSIZE);
        CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(1), A(PFSBUF));
        u8 crc = pf_data_crc(buffer);
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(0), A(1));
        CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(0), A(PFSBUF));
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(0), A(1));
        ret = (pp_ld_u8(ptr + 2) & 0xC0) >> 4;
        if (!ret) {
            if (crc != pp_ld_u8(ptr + 0x26)) {
                ret = pf_get_status(mq, channel);
                if (ret) break;
                ret = PFS_ERR_CONTRFAIL;
            }
        } else {
            ret = PFS_ERR_NOPACK;
        }
    } while (ret == PFS_ERR_CONTRFAIL && retry-- >= 0);
    CV(0x8000E5F4u, "", "__osSiRelAccess", 0);
    return ret;
}

/* __osPfsSelectBank 0x8000E850 (decomp name: same) */
static s32 pf_select_bank(u32 pfs, u8 bank)
{
    PP_FRAME(fp, BLOCKSIZE);
    for (int i = 0; i < BLOCKSIZE; i++) pp_st_u8(fp + (u32)i, bank);
    s32 ret = pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), CONT_BLOCK_DETECT, fp, 0);
    if (ret == 0) pp_st_u8(pfs + 0x65, bank);
    return ret;
}

/* ---- pack ID ------------------------------------------------------------------ */
/* __osSumcalc 0x8000EB00 */
static u16 pf_sumcalc(u32 ptr, s32 length)
{
    u32 sum = 0;
    for (s32 i = 0; i < length; i++) sum += pp_ld_u8(ptr + (u32)i);
    return (u16)(sum & 0xFFFF);
}
/* __osIdCheckSum 0x8000EB74: 14 halfwords, sum and sum of complements */
static void pf_id_checksum(u32 ptr, u16 *csum, u16 *icsum)
{
    u16 c = 0, ic = 0;
    for (u32 j = 0; j < 28; j += 2) { u16 d = pp_ld_u16(ptr + j); c += d; ic += (u16)~d; }
    *csum = c; *icsum = ic;
}
/* __osRepairPackId 0x8000EC70 (decomp __osRepairId): count the banks by
 * writing / reading back block 0 of each, then write a new ID to the four
 * ID blocks */
static s32 pf_repair_pack_id(u32 pfs, u32 badid, u32 newid)
{
    PP_FRAME(fp, 0x40);
    u32 temp = fp, comp = fp + 0x20;
    s32 ret = 0;
    int i, j = 0;
    pp_st_u32(newid + 0, 0xFFFFFFFFu);
    pp_st_u32(newid + 4, CI(0x8000C970u, "", "osGetCount", 0));
    pp_st_u64(newid + 8, pp_ld_u64(badid + 8));
    pp_st_u64(newid + 0x10, pp_ld_u64(badid + 0x10));
    SET_ACTIVEBANK_TO_ZERO(pfs);
    do {
        ERRCK(pf_select_bank(pfs, (u8)j));
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), 0, temp));
        pp_st_u8(temp, (u8)(j | 0x80));
        for (i = 1; i < BLOCKSIZE; i++) pp_st_u8(temp + (u32)i, (u8)~pp_ld_u8(temp + (u32)i));
        ERRCK(pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), 0, temp, 0));
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), 0, comp));
        for (i = 0; i < BLOCKSIZE; i++) if (pp_ld_u8(comp + (u32)i) != pp_ld_u8(temp + (u32)i)) break;
        if (i != BLOCKSIZE) break;
        if (j > 0) {
            ERRCK(pf_select_bank(pfs, 0));
            ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), 0, temp));
            if (pp_ld_u8(temp) != 0x80) break;
        }
        j++;
    } while (j < PFS_MAX_BANKS);
    SET_ACTIVEBANK_TO_ZERO(pfs);
    u8 mask = j > 0 ? 1 : 0;
    pp_st_u16(newid + 0x18, (u16)((pp_ld_u16(badid + 0x18) & (u16)~1) | mask));
    pp_st_u8(newid + 0x1A, (u8)j);
    pp_st_u8(newid + 0x1B, pp_ld_u8(badid + 0x1B));
    u16 cs, ics;
    pf_id_checksum(newid, &cs, &ics);
    pp_st_u16(newid + 0x1C, cs); pp_st_u16(newid + 0x1E, ics);
    static const u16 index[4] = { PFS_ID_0AREA, PFS_ID_1AREA, PFS_ID_2AREA, PFS_ID_3AREA };
    for (i = 0; i < 4; i++) ERRCK(pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), index[i], newid, 1));
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_ID_0AREA, temp));
    for (i = 0; i < BLOCKSIZE; i++) if (pp_ld_u8(temp + (u32)i) != pp_ld_u8(newid + (u32)i)) return PFS_ERR_DEVICE;
    return 0;
}
/* __osCheckPackId 0x8000EFC0 (decomp __osCheckId): find a backup ID with a
 * good checksum and copy it over the others */
static s32 pf_check_pack_id(u32 pfs, u32 temp)
{
    static const u16 index[4] = { PFS_ID_0AREA, PFS_ID_1AREA, PFS_ID_2AREA, PFS_ID_3AREA };
    s32 ret = 0;
    int i, j;
    u16 sum, isum;
    SET_ACTIVEBANK_TO_ZERO(pfs);
    for (i = 1; i < 4; i++) {
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), index[i], temp));
        pf_id_checksum(temp, &sum, &isum);
        if (pp_ld_u16(temp + 0x1C) == sum && pp_ld_u16(temp + 0x1E) == isum) break;
    }
    if (i == 4) return PFS_ERR_ID_FATAL;
    for (j = 0; j < 4; j++)
        if (j != i) ERRCK(pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), index[j], temp, 1));
    return 0;
}
/* the OSPfs geometry from an ID (osPfsInitPak / __osGetId) */
static void pf_set_geometry(u32 pfs, u32 id)
{
    m_copy(id, pfs + 0x0C, BLOCKSIZE);
    pp_st_s32(pfs + 0x4C, pp_ld_u8(id + 0x1B));
    u8 banks = pp_ld_u8(id + 0x1A);
    pp_st_u8(pfs + 0x64, banks);
    pp_st_s32(pfs + 0x60, 1 + DEF_DIR_PAGES + 2 * banks);
    pp_st_s32(pfs + 0x50, DEF_DIR_PAGES * PFS_ONE_PAGE);
    pp_st_s32(pfs + 0x54, 1 * PFS_ONE_PAGE);
    pp_st_s32(pfs + 0x58, (1 + banks) * PFS_ONE_PAGE);
    pp_st_s32(pfs + 0x5C, (1 + banks) * PFS_ONE_PAGE + banks * PFS_ONE_PAGE);
}
/* __osGetId 0x8000F124 (decomp name: same): re-read the ID (repairing it) */
static s32 pf_get_id(u32 pfs)
{
    PP_FRAME(fp, 0x40);
    u32 temp = fp, newid = fp + 0x20, id = temp;
    u16 sum, isum;
    s32 ret;
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_ID_0AREA, temp));
    pf_id_checksum(temp, &sum, &isum);
    if (pp_ld_u16(id + 0x1C) != sum || pp_ld_u16(id + 0x1E) != isum) {
        ret = pf_check_pack_id(pfs, id);
        if (ret == PFS_ERR_ID_FATAL) {
            ERRCK(pf_repair_pack_id(pfs, id, newid));
            id = newid;
        } else if (ret != 0) {
            return ret;
        }
    }
    if ((pp_ld_u16(id + 0x18) & 1) == 0) {
        ERRCK(pf_repair_pack_id(pfs, id, newid));
        id = newid;
        if ((pp_ld_u16(id + 0x18) & 1) == 0) return PFS_ERR_DEVICE;
    }
    pf_set_geometry(pfs, id);
    pp_st_s32(pfs + 0x50, 16);
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_LABEL_AREA, pfs + 0x2C));
    return 0;
}
/* __osCheckId 0x8000F2D0 (decomp osPfsReadWriteFile_pages): is it still the
 * same pak (ID block 1 against pfs->id) */
static s32 pf_check_id(u32 pfs)
{
    PP_FRAME(fp, BLOCKSIZE);
    s32 ret;
    if (P_ACTBANK(pfs) != 0) {
        ret = pf_select_bank(pfs, 0);
        if (ret == PFS_ERR_NEW_PACK) ret = pf_select_bank(pfs, 0);
        if (ret != 0) return ret;
    }
    ret = pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_ID_0AREA, fp);
    if (ret != 0) {
        if (ret != PFS_ERR_NEW_PACK) return ret;
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_ID_0AREA, fp));
    }
    if (m_cmp(pfs + 0x0C, fp, BLOCKSIZE) != 0) return PFS_ERR_NEW_PACK;
    return 0;
}

/* ---- inodes ------------------------------------------------------------------- */
/* __osPfsRWInode 0x8000F3A4 (decomp: no C; ROM words): the 256-byte inode
 * table of `bank` (and its mirror on write), checksum in byte 1, through the
 * one-bank cache */
static s32 pf_rw_inode(u32 pfs, u32 inode, u8 flag, u8 bank)
{
    s32 ret;
    int j;
    if (flag == PFS_READ && bank == pp_ld_u8(ICACHE_BK) && P_CHANNEL(pfs) == pp_ld_s32(ICACHE_CH)) {
        m_copy(ICACHE, inode, 0x100);
        return 0;
    }
    SET_ACTIVEBANK_TO_ZERO(pfs);
    int offset = bank > 0 ? 1 : P_ISTART(pfs);
    if (flag == PFS_WRITE)
        pp_st_u8(inode + 1, (u8)pf_sumcalc(inode + 2u * (u32)offset, (128 - offset) * 2));
    for (j = 0; j < PFS_ONE_PAGE; j++) {
        u32 addr = inode + (u32)j * BLOCKSIZE;
        if (flag == PFS_WRITE) {
            ret = pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_INODE(pfs) + bank * PFS_ONE_PAGE + j), addr, 0);
            ret = pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_MINODE(pfs) + bank * PFS_ONE_PAGE + j), addr, 0);
        } else {
            ret = pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_INODE(pfs) + bank * PFS_ONE_PAGE + j), addr);
        }
        if (ret != 0) return ret;
    }
    if (flag == PFS_READ) {
        u8 sum = (u8)pf_sumcalc(inode + 2u * (u32)offset, (128 - offset) * 2);
        if (sum != pp_ld_u8(inode + 1)) {
            for (j = 0; j < PFS_ONE_PAGE; j++)
                pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_MINODE(pfs) + bank * PFS_ONE_PAGE + j), inode + (u32)j * BLOCKSIZE);
            if ((u8)pf_sumcalc(inode + 2u * (u32)offset, (128 - offset) * 2) != pp_ld_u8(inode + 1)) return PFS_ERR_INCONSISTENT;
            for (j = 0; j < PFS_ONE_PAGE; j++)
                pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_INODE(pfs) + bank * PFS_ONE_PAGE + j), inode + (u32)j * BLOCKSIZE, 0);
        }
    }
    pp_st_u8(ICACHE_BK, bank);
    m_copy(inode, ICACHE, 0x100);
    pp_st_s32(ICACHE_CH, P_CHANNEL(pfs));
    return 0;
}

/* ---- initialisation --------------------------------------------------------------- */
/* __osPfsCheckRamArea 0x80009E18 (decomp __osTimerInterrupt): is block 0 RAM
 * (write 0..31, read back, restore) */
static s32 pf_check_ram_area(u32 pfs)
{
    PP_FRAME(fp, 0x60);
    u32 temp1 = fp, temp2 = fp + 0x20, save = fp + 0x40;
    s32 ret = 0;
    ERRCK(pf_select_bank(pfs, 0));
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), 0, save));
    for (int i = 0; i < BLOCKSIZE; i++) pp_st_u8(temp1 + (u32)i, (u8)i);
    ERRCK(pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), 0, temp1, 0));
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), 0, temp2));
    if (m_cmp(temp1, temp2, BLOCKSIZE) != 0) return PFS_ERR_DEVICE;
    return pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), 0, save, 0);
}

static s32 pf_checker(u32 pfs);

/* osPfsInitPak 0x80009C10 (decomp name: same) */
static s32 pf_init_pak(u32 queue, u32 pfs, s32 channel)
{
    PP_FRAME(fp, 0x40);
    u32 temp = fp, newid = fp + 0x20, id;
    s32 ret;
    u16 sum, isum;
    CV(0x8000E5B0u, "", "__osSiGetAccess", 0);
    ret = pf_get_status(queue, channel);
    CV(0x8000E5F4u, "", "__osSiRelAccess", 0);
    if (ret != 0) return ret;
    pp_st_u32(pfs + 4, queue);
    pp_st_s32(pfs + 8, channel);
    pp_st_s32(pfs + 0, 0);
    ERRCK(pf_check_ram_area(pfs));
    ERRCK(pf_select_bank(pfs, 0));
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_ID_0AREA, temp));
    pf_id_checksum(temp, &sum, &isum);
    id = temp;
    if (pp_ld_u16(id + 0x1C) != sum || pp_ld_u16(id + 0x1E) != isum) {
        ret = pf_check_pack_id(pfs, id);
        if (ret != 0) { pp_st_s32(pfs, P_STATUS(pfs) | PFS_ID_BROKEN); return ret; }
    }
    if (!(pp_ld_u16(id + 0x18) & 1)) {
        ret = pf_repair_pack_id(pfs, id, newid);
        if (ret != 0) {
            if (ret == PFS_ERR_ID_FATAL) pp_st_s32(pfs, P_STATUS(pfs) | PFS_ID_BROKEN);
            return ret;
        }
        id = newid;
        if (!(pp_ld_u16(id + 0x18) & 1)) return PFS_ERR_DEVICE;
    }
    pf_set_geometry(pfs, id);
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), PFS_LABEL_AREA, pfs + 0x2C));
    ret = pf_checker(pfs);
    pp_st_s32(pfs, P_STATUS(pfs) | PFS_INITIALIZED);
    return ret;
}

/* osPfsRepairId 0x8000A2F0 (decomp osMotorStop; ROM words): re-read / repair
 * the ID of an initialised (or ID-broken) pak */
static s32 pf_repair_id(u32 pfs)
{
    s32 ret = PFS_ERR_INVALID;
    if (P_STATUS(pfs) & (PFS_INITIALIZED | PFS_ID_BROKEN)) {
        ret = pf_get_id(pfs);
        if (ret == 0) pp_st_s32(pfs, P_STATUS(pfs) & ~PFS_ID_BROKEN);
    }
    return ret;
}

/* ---- Rumble Pak ------------------------------------------------------------------ */
/* _MakeMotorData 0x8000A088 (decomp __osMotorAccess): the write block for the
 * motor register (block 0x600 = address 0xC000) in channel's PIF buffer */
static void pf_make_motor_data(s32 channel, u32 mdata)
{
    u32 ptr = mdata;
    for (s32 i = 0; i < channel; i++) pp_st_u8(ptr++, 0);
    pp_st_u8(ptr + 0, 0xFF); pp_st_u8(ptr + 1, 0x23); pp_st_u8(ptr + 2, 1); pp_st_u8(ptr + 3, 3);
    pp_st_u8(ptr + 4, CONT_BLOCK_RUMBLE >> 3);
    pp_st_u8(ptr + 5, (u8)(pf_addr_crc(CONT_BLOCK_RUMBLE) | (u8)(CONT_BLOCK_RUMBLE << 5)));
    m_zero(ptr + 6, 32);          /* the ROM leaves its stack bytes here; __osMotorAccess fills them */
    pp_st_u8(ptr + 0x26, 0xFF);
    pp_st_u8(ptr + 0x27, 0xFE);
}
/* osMotorInit 0x8000A194 (decomp osMotorStart): is it a Rumble Pak (bank
 * register 0x8000 answers 0x80 after 0x80 was written, not 0xFE after 0xFE) */
static s32 pf_motor_init(u32 mq, u32 pfs, s32 channel)
{
    PP_FRAME(fp, BLOCKSIZE);
    s32 ret;
    pp_st_u32(pfs + 4, mq);
    pp_st_s32(pfs + 8, channel);
    pp_st_u8(pfs + 0x65, 0xFF);
    pp_st_s32(pfs + 0, 0);
    ret = pf_select_bank(pfs, 0xFE);
    if (ret == PFS_ERR_NEW_PACK) ret = pf_select_bank(pfs, 0x80);
    if (ret != 0) return ret;
    ret = pf_ram_read(mq, channel, CONT_BLOCK_DETECT, fp);
    if (ret == PFS_ERR_NEW_PACK) ret = PFS_ERR_CONTRFAIL;
    if (ret != 0) return ret;
    if (pp_ld_u8(fp + 31) == 0xFE) return PFS_ERR_DEVICE;
    ret = pf_select_bank(pfs, 0x80);
    if (ret == PFS_ERR_NEW_PACK) ret = PFS_ERR_CONTRFAIL;
    if (ret != 0) return ret;
    ret = pf_ram_read(mq, channel, CONT_BLOCK_DETECT, fp);
    if (ret == PFS_ERR_NEW_PACK) ret = PFS_ERR_CONTRFAIL;
    if (ret != 0) return ret;
    if (pp_ld_u8(fp + 31) != 0x80) return PFS_ERR_DEVICE;
    if (!(P_STATUS(pfs) & PFS_MOTOR_INITIALIZED)) pf_make_motor_data(channel, MOTORBUF + (u32)channel * 64u);
    pp_st_s32(pfs, PFS_MOTOR_INITIALIZED);
    return 0;
}
/* __osMotorAccess 0x80009F20 (decomp osMotorInit): osMotorStart (flag 1) /
 * osMotorStop (flag 0): 32 bytes of flag to the motor register */
static s32 pf_motor_access(u32 pfs, s32 flag)
{
    PP_FRAME(fp, 8);
    s32 ret;
    s32 channel = P_CHANNEL(pfs);
    u32 buf = MOTORBUF + (u32)channel * 64u, ptr = buf;
    if (!(P_STATUS(pfs) & PFS_MOTOR_INITIALIZED)) return PFS_ERR_INVALID;
    CV(0x8000E5B0u, "", "__osSiGetAccess", 0);
    pp_st_u32(buf + 0x3C, 1);
    ptr += (u32)channel;
    for (int i = 0; i < BLOCKSIZE; i++) pp_st_u8(ptr + 6 + (u32)i, (u8)flag);
    pp_st_u8(LASTCMD, 0xFE);
    CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(1), A(buf));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(P_QUEUE(pfs)), A(0), A(1));
    CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(0), A(buf));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(P_QUEUE(pfs)), A(0), A(1));
    (void)fp;
    ret = pp_ld_u8(ptr + 2) & 0xC0;
    if (!ret) {
        if (!flag) { if (pp_ld_u8(ptr + 0x26) != 0) ret = PFS_ERR_CONTRFAIL; }
        else if (pp_ld_u8(ptr + 0x26) != 0xEB) ret = PFS_ERR_CONTRFAIL;
    }
    CV(0x8000E5F4u, "", "__osSiRelAccess", 0);
    return ret;
}

/* ---- files ------------------------------------------------------------------------ */
/* osPfsFindFile 0x8000A350 (decomp osPfsAllocate) */
static s32 pf_find_file(u32 pfs, u16 company_code, u32 game_code, u32 game_name, u32 ext_name, u32 file_no)
{
    PP_FRAME(fp, BLOCKSIZE);
    u32 dir = fp;
    s32 ret = 0;
    if (!(P_STATUS(pfs) & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    ERRCK(pf_check_id(pfs));
    for (s32 j = 0; j < P_DIRSIZE(pfs); j++) {
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + j), dir));
        ERRCK(pf_get_status(P_QUEUE(pfs), P_CHANNEL(pfs)));
        if (pp_ld_u16(dir + 4) == company_code && pp_ld_u32(dir + 0) == game_code) {
            int fail = 0, i;
            if (game_name != 0)
                for (i = 0; i < 16; i++) if (pp_ld_u8(dir + 0x10 + (u32)i) != pp_ld_u8(game_name + (u32)i)) { fail = 1; break; }
            if (ext_name != 0 && !fail)
                for (i = 0; i < 4; i++) if (pp_ld_u8(dir + 0xC + (u32)i) != pp_ld_u8(ext_name + (u32)i)) { fail = 1; break; }
            if (!fail) { pp_st_s32(file_no, j); return ret; }
        }
    }
    pp_st_s32(file_no, -1);
    return PFS_ERR_INVALID;
}

/* osPfsFileState 0x8000A520 (decomp osPfsDeleteFile) */
static s32 pf_file_state(u32 pfs, s32 file_no, u32 state)
{
    PP_FRAME(fp, 0x120);
    u32 inode = fp, dir = fp + 0x100;
    s32 ret;
    if (file_no >= P_DIRSIZE(pfs) || file_no < 0) return PFS_ERR_INVALID;
    if (!(P_STATUS(pfs) & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    ERRCK(pf_check_id(pfs));
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + file_no), dir));
    if (pp_ld_u16(dir + 4) == 0 || pp_ld_u32(dir + 0) == 0) return PFS_ERR_INVALID;
    int pages = 0;
    u16 next = pp_ld_u16(dir + 6);
    u8 bank = 0xFF;
    for (;;) {
        if (next < (u32)P_ISTART(pfs)) break;
        if (IBANK(next) != bank) {
            bank = IBANK(next);
            ERRCK(pf_rw_inode(pfs, inode, PFS_READ, bank));
        }
        pages++;
        next = IPAGE(inode, IPG(next));
    }
    if (next != PFS_EOF) return PFS_ERR_INCONSISTENT;
    pp_st_u32(state + 0, (u32)(pages * PFS_ONE_PAGE * BLOCKSIZE));
    pp_st_u16(state + 8, pp_ld_u16(dir + 4));
    pp_st_u32(state + 4, pp_ld_u32(dir + 0));
    m_copy(dir + 0x10, state + 0xE, 16);
    m_copy(dir + 0xC, state + 0xA, 4);
    return pf_get_status(P_QUEUE(pfs), P_CHANNEL(pfs));
}

/* __osPfsReleasePages 0x8000A8D8 (decomp osPfsFindFile): free the chain from
 * start_page in this bank's inode; *last_page = the link out of the bank */
static s32 pf_release_pages(u32 pfs, u32 inode, u8 start_page, u8 bank, u16 *last_page)
{
    u16 next = (u16)((bank << 8) + start_page), old;
    do {
        old = next;
        next = IPAGE(inode, IPG(next));
        SET_IPAGE(inode, IPG(old), PFS_PAGE_NOT_USED);
    } while (next >= (u32)P_ISTART(pfs) && IBANK(next) == bank);
    *last_page = next;
    return 0;
}

/* osPfsDeleteFile 0x8000A700 (decomp osPfsRename) */
static s32 pf_delete_file(u32 pfs, u16 company_code, u32 game_code, u32 game_name, u32 ext_name)
{
    PP_FRAME(fp, 0x128);
    u32 inode = fp, dir = fp + 0x100, file_no = fp + 0x120;
    s32 ret;
    u16 last_page;
    if (company_code == 0 || game_code == 0) return PFS_ERR_INVALID;
    ERRCK(pf_find_file(pfs, company_code, game_code, game_name, ext_name, file_no));
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + pp_ld_s32(file_no)), dir));
    u8 startpage = IPG(pp_ld_u16(dir + 6));
    u8 bank;
    for (bank = IBANK(pp_ld_u16(dir + 6)); bank < P_BANKS(pfs);) {
        ERRCK(pf_rw_inode(pfs, inode, PFS_READ, bank));
        ERRCK(pf_release_pages(pfs, inode, startpage, bank, &last_page));
        ERRCK(pf_rw_inode(pfs, inode, PFS_WRITE, bank));
        if (last_page == PFS_EOF) break;
        bank = IBANK(last_page);
        startpage = IPG(last_page);
    }
    if (bank >= P_BANKS(pfs)) return PFS_ERR_INCONSISTENT;
    m_zero(dir, BLOCKSIZE);
    return pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + pp_ld_s32(file_no)), dir, 0);
}

/* osPfsFreeBlocks 0x8000B240 (decomp name: same) */
static s32 pf_free_blocks(u32 pfs, u32 bytes_not_used)
{
    PP_FRAME(fp, 0x100);
    u32 inode = fp;
    s32 ret = 0;
    int pages = 0;
    if (!(P_STATUS(pfs) & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    ERRCK(pf_check_id(pfs));
    for (u8 bank = 0; bank < P_BANKS(pfs); bank++) {
        ERRCK(pf_rw_inode(pfs, inode, PFS_READ, bank));
        int offset = bank > 0 ? 1 : P_ISTART(pfs);
        for (int j = offset; j < 128; j++) if (IPAGE(inode, j) == PFS_PAGE_NOT_USED) pages++;
    }
    pp_st_s32(bytes_not_used, pages * PFS_ONE_PAGE * BLOCKSIZE);
    return 0;
}

/* __osPfsDeclearPage 0x8000ACA4 (decomp name: same): claim free pages of one bank */
static s32 pf_declear_page(u32 pfs, u32 inode, int file_size_in_pages, int *first_page, u8 bank, int *decleared, int *last_page)
{
    int j, spage, old_page;
    int offset = bank > 0 ? 1 : P_ISTART(pfs);
    for (j = offset; j < 128; j++) if (IPAGE(inode, j) == PFS_PAGE_NOT_USED) break;
    if (j == 128) { *first_page = -1; return 0; }
    spage = j;
    *decleared = 1;
    old_page = j;
    j++;
    while (file_size_in_pages > *decleared && j < 128) {
        if (IPAGE(inode, j) == PFS_PAGE_NOT_USED) {
            SET_IPAGE(inode, old_page, MKIP(bank, j));
            old_page = j;
            (*decleared)++;
        }
        j++;
    }
    *first_page = spage;
    if (j == 128 && file_size_in_pages > *decleared) {
        *last_page = old_page;
    } else {
        SET_IPAGE(inode, old_page, PFS_EOF);
        *last_page = 0;
    }
    return 0;
}

/* osPfsAllocateFile 0x8000A970 (decomp osPfsReadWriteFile) */
static s32 pf_allocate_file(u32 pfs, u16 company_code, u32 game_code, u32 game_name, u32 ext_name,
                            s32 file_size_in_bytes, u32 file_no)
{
    PP_FRAME(fp, 0x228);
    u32 inode = fp, backup_inode = fp + 0x100, dir = fp + 0x200, bytes = fp + 0x220;
    int start_page = 0, decleared = 0, last_page = 0, old_last_page = 0, firsttime = 0;
    u8 bank, old_bank = 0;
    u16 fpage = 0;
    s32 ret = 0;
    if (company_code == 0 || game_code == 0) return PFS_ERR_INVALID;
    int file_size_in_pages = (file_size_in_bytes + BLOCKSIZE * PFS_ONE_PAGE - 1) / (BLOCKSIZE * PFS_ONE_PAGE);
    if ((ret = pf_find_file(pfs, company_code, game_code, game_name, ext_name, file_no)) != 0 && ret != PFS_ERR_INVALID) return ret;
    if (pp_ld_s32(file_no) != -1) return PFS_ERR_EXIST;
    ret = pf_free_blocks(pfs, bytes);
    if (file_size_in_bytes > pp_ld_s32(bytes)) return PFS_DATA_FULL;
    if (file_size_in_pages == 0) return PFS_ERR_INVALID;
    if ((ret = pf_find_file(pfs, 0, 0, 0, 0, file_no)) != 0 && ret != PFS_ERR_INVALID) return ret;
    if (pp_ld_s32(file_no) == -1) return PFS_DIR_FULL;
    for (bank = 0; bank < P_BANKS(pfs); bank++) {
        ERRCK(pf_rw_inode(pfs, inode, PFS_READ, bank));
        ERRCK(pf_declear_page(pfs, inode, file_size_in_pages, &start_page, bank, &decleared, &last_page));
        if (start_page != -1) {
            if (firsttime == 0) {
                fpage = MKIP(bank, start_page);
            } else {
                SET_IPAGE(backup_inode, old_last_page, MKIP(bank, start_page));
                ERRCK(pf_rw_inode(pfs, backup_inode, PFS_WRITE, old_bank));
            }
            if (file_size_in_pages > decleared) {
                m_copy(inode, backup_inode, 0x100);
                old_last_page = last_page;
                old_bank = bank;
                file_size_in_pages -= decleared;
                firsttime++;
            } else {
                file_size_in_pages = 0;
                ERRCK(pf_rw_inode(pfs, inode, PFS_WRITE, bank));
                break;
            }
        }
    }
    if (file_size_in_pages > 0 || start_page == -1) return PFS_ERR_INCONSISTENT;
    pp_st_u16(dir + 6, fpage);
    pp_st_u16(dir + 4, company_code);
    pp_st_u32(dir + 0, game_code);
    pp_st_u16(dir + 0xA, 0);
    m_copy(game_name, dir + 0x10, 16);
    m_copy(ext_name, dir + 0xC, 4);
    /* status (+8) / reserved (+9): the ROM writes its frame bytes there; cleared here */
    pp_st_u8(dir + 8, 0);
    pp_st_u8(dir + 9, 0);
    return pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + pp_ld_s32(file_no)), dir, 0);
}

/* __osPfsGetNextPage 0x8000ADF0 (decomp osPfsGetFileStat) */
static s32 pf_get_next_page(u32 pfs, u8 *bank, u32 inode, u16 *page)
{
    s32 ret;
    if (IBANK(*page) != *bank) {
        *bank = IBANK(*page);
        ERRCK(pf_rw_inode(pfs, inode, PFS_READ, *bank));
    }
    *page = IPAGE(inode, IPG(*page));
    if (!check_ipage(pfs, *page)) {
        if (*page == PFS_EOF) return PFS_ERR_INVALID;
        return PFS_ERR_INCONSISTENT;
    }
    return 0;
}

/* osPfsReadWriteFile 0x8000AEC4 (decomp osPfsGetFileSize) */
static s32 pf_read_write_file(u32 pfs, s32 file_no, u8 flag, s32 offset, s32 size_in_bytes, u32 data_buffer)
{
    PP_FRAME(fp, 0x120);
    u32 inode = fp, dir = fp + 0x100;
    s32 ret;
    if (file_no >= P_DIRSIZE(pfs) || file_no < 0) return PFS_ERR_INVALID;
    if (size_in_bytes <= 0 || (size_in_bytes % BLOCKSIZE) != 0) return PFS_ERR_INVALID;
    if (offset < 0 || (offset % BLOCKSIZE) != 0) return PFS_ERR_INVALID;
    if (!(P_STATUS(pfs) & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    if (pf_check_id(pfs) == PFS_ERR_NEW_PACK) return PFS_ERR_NEW_PACK;
    SET_ACTIVEBANK_TO_ZERO(pfs);
    ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + file_no), dir));
    if (pp_ld_u16(dir + 4) == 0 || pp_ld_u32(dir + 0) == 0) return PFS_ERR_INVALID;
    u16 cur_page = pp_ld_u16(dir + 6);
    if (!check_ipage(pfs, cur_page)) {
        if (cur_page == PFS_EOF) return PFS_ERR_INVALID;
        return PFS_ERR_INCONSISTENT;
    }
    if (flag == PFS_READ && (pp_ld_u8(dir + 8) & DIR_STATUS_OCCUPIED) == 0) return PFS_ERR_BAD_DATA;
    u8 bank = 0xFF;
    int cur_block = offset / BLOCKSIZE;
    while (cur_block >= PFS_ONE_PAGE) {
        ERRCK(pf_get_next_page(pfs, &bank, inode, &cur_page));
        cur_block -= PFS_ONE_PAGE;
    }
    int siz_block = size_in_bytes / BLOCKSIZE;
    u32 buffer = data_buffer;
    while (siz_block > 0) {
        if (cur_block == PFS_ONE_PAGE) {
            ERRCK(pf_get_next_page(pfs, &bank, inode, &cur_page));
            cur_block = 0;
        }
        if (P_ACTBANK(pfs) != IBANK(cur_page)) ERRCK(pf_select_bank(pfs, IBANK(cur_page)));
        u16 blockno = (u16)(IPG(cur_page) * PFS_ONE_PAGE + cur_block);
        if (flag == PFS_READ) ret = pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), blockno, buffer);
        else ret = pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), blockno, buffer, 0);
        if (ret != 0) return ret;
        buffer += BLOCKSIZE;
        cur_block++;
        siz_block--;
    }
    if (flag == PFS_WRITE && (pp_ld_u8(dir + 8) & DIR_STATUS_OCCUPIED) == 0) {
        pp_st_u8(dir + 8, (u8)(pp_ld_u8(dir + 8) | DIR_STATUS_OCCUPIED));
        SET_ACTIVEBANK_TO_ZERO(pfs);
        ERRCK(pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + file_no), dir, 0));
    }
    return pf_get_status(P_QUEUE(pfs), P_CHANNEL(pfs));
}

/* ---- the checker -------------------------------------------------------------------- */
/* __OSInodeCache on the frame: inode (256) +0, bank +0x100, map[256] +0x101 */
/* corrupted_init 0x8000B918 (decomp __osPfsCheckPages) */
static s32 pf_corrupted_init(u32 pfs, u32 cache)
{
    PP_FRAME(fp, 0x100);
    u32 tmp_inode = fp;
    s32 ret;
    m_zero(cache + 0x101, 256);
    pp_st_u8(cache + 0x100, 0xFF);
    for (u8 bank = 0; bank < P_BANKS(pfs); bank++) {
        int offset = bank > 0 ? 1 : P_ISTART(pfs);
        ret = pf_rw_inode(pfs, tmp_inode, PFS_READ, bank);
        if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
        for (int i = offset; i < 128; i++) {
            u16 tp = IPAGE(tmp_inode, i);
            if (tp >= (u32)P_ISTART(pfs) && IBANK(tp) != bank) {
                int n = ((IPG(tp) & 0x7F) / 4) + ((IBANK(tp) % 8) * BLOCKSIZE);
                pp_st_u8(cache + 0x101 + (u32)n, (u8)(pp_ld_u8(cache + 0x101 + (u32)n) | (1 << (bank % 8))));
            }
        }
    }
    return 0;
}
/* corrupted 0x8000BBF0 (decomp __osPfsPageCheck): how often fpage is linked
 * (0 / 1), NEW_PACK if twice */
static s32 pf_corrupted(u32 pfs, u16 fpage, u32 cache)
{
    int hit = 0;
    s32 ret = 0;
    int n = (IPG(fpage) / 4) + (IBANK(fpage) % 8) * BLOCKSIZE;
    for (u8 bank = 0; bank < P_BANKS(pfs); bank++) {
        int offset = bank > 0 ? 1 : P_ISTART(pfs);
        if (bank == IBANK(fpage) || (pp_ld_u8(cache + 0x101 + (u32)n) & (1 << (bank % 8)))) {
            if (bank != pp_ld_u8(cache + 0x100)) {
                ret = pf_rw_inode(pfs, cache, PFS_READ, bank);
                if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
                pp_st_u8(cache + 0x100, bank);
            }
            for (int j = offset; hit < 2 && j < 128; j++) if (IPAGE(cache, j) == fpage) hit++;
            if (hit >= 2) return PFS_ERR_NEW_PACK;
        }
    }
    return hit;
}
/* osPfsChecker 0x8000B3E0 (decomp name: same): drop directory entries with a
 * broken chain, rebuild the inode tables from the surviving chains */
static s32 pf_checker(u32 pfs)
{
    PP_FRAME(fp, 0x100 + 0x100 + 0x20 + 0x20 + 0x204);
    u32 checked_inode = fp, tmp_inode = fp + 0x100, tmp_dir = fp + 0x200, file_next = fp + 0x220, cache = fp + 0x240;
    s32 ret, cc = 0, cl;
    int j, fixed = 0, offset;
    u8 bank, oldbank = 254;
    u16 next_page = 0;
    ret = pf_check_id(pfs);
    if (ret == PFS_ERR_NEW_PACK) ret = pf_get_id(pfs);
    if (ret != 0) return ret;
    ERRCK(pf_corrupted_init(pfs, cache));
    for (j = 0; j < P_DIRSIZE(pfs); j++) {
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + j), tmp_dir));
        if (pp_ld_u16(tmp_dir + 4) != 0 || pp_ld_u32(tmp_dir + 0) != 0) {
            if (pp_ld_u16(tmp_dir + 4) == 0 || pp_ld_u32(tmp_dir + 0) == 0) {
                cc = -1;
            } else {
                next_page = pp_ld_u16(tmp_dir + 6);
                cl = cc = 0;
                bank = 255;
                while (check_ipage(pfs, next_page)) {
                    if (bank != IBANK(next_page)) {
                        bank = IBANK(next_page);
                        if (oldbank != bank) {
                            ret = pf_rw_inode(pfs, tmp_inode, PFS_READ, bank);
                            oldbank = bank;
                        }
                        if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
                    }
                    if ((cc = pf_corrupted(pfs, next_page, cache) - cl) != 0) break;
                    cl = 1;
                    next_page = IPAGE(tmp_inode, IPG(next_page));
                }
            }
            if (cc != 0 || next_page != PFS_EOF) {
                m_zero(tmp_dir, BLOCKSIZE);
                SET_ACTIVEBANK_TO_ZERO(pfs);
                ERRCK(pf_ram_write(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + j), tmp_dir, 0));
                fixed++;
            }
        }
    }
    for (j = 0; j < P_DIRSIZE(pfs); j++) {
        ERRCK(pf_ram_read(P_QUEUE(pfs), P_CHANNEL(pfs), (u16)(P_DIRTAB(pfs) + j), tmp_dir));
        if (pp_ld_u16(tmp_dir + 4) != 0 && pp_ld_u32(tmp_dir + 0) != 0 && pp_ld_u16(tmp_dir + 6) >= (u16)P_ISTART(pfs))
            pp_st_u16(file_next + 2u * (u32)j, pp_ld_u16(tmp_dir + 6));
        else
            pp_st_u16(file_next + 2u * (u32)j, 0);
    }
    for (bank = 0; bank < P_BANKS(pfs); bank++) {
        ret = pf_rw_inode(pfs, tmp_inode, PFS_READ, bank);
        if (ret != 0 && ret != PFS_ERR_INCONSISTENT) return ret;
        offset = bank > 0 ? 1 : P_ISTART(pfs);
        for (j = 0; j < offset; j++) SET_IPAGE(checked_inode, j, IPAGE(tmp_inode, j));
        for (; j < 128; j++) SET_IPAGE(checked_inode, j, PFS_PAGE_NOT_USED);
        for (j = 0; j < P_DIRSIZE(pfs); j++) {
            for (;;) {
                u16 fn = pp_ld_u16(file_next + 2u * (u32)j);
                if (!(IBANK(fn) == bank && fn >= (u16)P_ISTART(pfs))) break;
                u8 pp = IPG(fn);
                u16 v = IPAGE(tmp_inode, pp);
                SET_IPAGE(checked_inode, pp, v);
                pp_st_u16(file_next + 2u * (u32)j, v);
            }
        }
        ERRCK(pf_rw_inode(pfs, checked_inode, PFS_WRITE, bank));
    }
    if (fixed) pp_st_s32(pfs, P_STATUS(pfs) | PFS_CORRUPTED);
    else pp_st_s32(pfs, P_STATUS(pfs) & ~PFS_CORRUPTED);
    return 0;
}

/* ---- adapters ------------------------------------------------------------------------- */
/* BOOT_PFS_TRACE=1: one stderr line per call of a library entry point the game calls */
static int g_trace = -1;
static s32 tr(const char *nm, const PPArg *a, int n, s32 ret)
{
    if (g_trace < 0) g_trace = getenv("BOOT_PFS_TRACE") != NULL;
    if (!g_trace) return ret;
    fprintf(stderr, "[pfs] field %u %s(", boot_os_field(), nm);
    for (int i = 0; i < n; i++) fprintf(stderr, "%s0x%X", i ? ", " : "", a[i].v.i);
    fprintf(stderr, ") = %d\n", ret);
    return ret;
}
#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define I(k) (a[k].v.i)
static PPRet t_init_pak(const PPArg *a)    { RET0; r.i = (u32)tr("osPfsInitPak", a, 3, pf_init_pak(I(0), I(1), (s32)I(2))); return r; }
static PPRet t_check_ram(const PPArg *a)   { RET0; r.i = (u32)pf_check_ram_area(I(0)); return r; }
static PPRet t_motor_access(const PPArg *a){ RET0; r.i = (u32)tr("__osMotorAccess", a, 2, pf_motor_access(I(0), (s32)I(1))); return r; }
static PPRet t_make_motor(const PPArg *a)  { RET0; pf_make_motor_data((s32)I(0), I(1)); return r; }
static PPRet t_motor_init(const PPArg *a)  { RET0; r.i = (u32)tr("osMotorInit", a, 3, pf_motor_init(I(0), I(1), (s32)I(2))); return r; }
static PPRet t_repair_id(const PPArg *a)   { RET0; r.i = (u32)tr("osPfsRepairId", a, 1, pf_repair_id(I(0))); return r; }
static PPRet t_find_file(const PPArg *a)   { RET0; r.i = (u32)tr("osPfsFindFile", a, 6, pf_find_file(I(0), (u16)I(1), I(2), I(3), I(4), I(5))); return r; }
static PPRet t_file_state(const PPArg *a)  { RET0; r.i = (u32)tr("osPfsFileState", a, 3, pf_file_state(I(0), (s32)I(1), I(2))); return r; }
static PPRet t_delete_file(const PPArg *a) { RET0; r.i = (u32)tr("osPfsDeleteFile", a, 5, pf_delete_file(I(0), (u16)I(1), I(2), I(3), I(4))); return r; }
static PPRet t_release(const PPArg *a)
{   /* last_page: a pointer to an __OSInodeUnit on the mirror */
    RET0; u16 lp; r.i = (u32)pf_release_pages(I(0), I(1), (u8)I(2), (u8)I(3), &lp); pp_st_u16(I(4), lp); return r;
}
static PPRet t_alloc_file(const PPArg *a)  { RET0; r.i = (u32)tr("osPfsAllocateFile", a, 7, pf_allocate_file(I(0), (u16)I(1), I(2), I(3), I(4), (s32)I(5), I(6))); return r; }
static PPRet t_declear(const PPArg *a)
{   /* (pfs, inode, pages, *first_page, bank, *decleared, *last_page): int pointers on the mirror */
    RET0; int fp_, d, lp;
    r.i = (u32)pf_declear_page(I(0), I(1), (int)I(2), &fp_, (u8)I(4), &d, &lp);
    pp_st_s32(I(3), fp_);
    if (fp_ != -1) { pp_st_s32(I(5), d); pp_st_s32(I(6), lp); }
    return r;
}
static PPRet t_next_page(const PPArg *a)
{
    RET0; u8 b = pp_ld_u8(I(1)); u16 pg = pp_ld_u16(I(3));
    r.i = (u32)pf_get_next_page(I(0), &b, I(2), &pg);
    pp_st_u8(I(1), b); pp_st_u16(I(3), pg); return r;
}
static PPRet t_rw_file(const PPArg *a)     { RET0; r.i = (u32)tr("osPfsReadWriteFile", a, 6, pf_read_write_file(I(0), (s32)I(1), (u8)I(2), (s32)I(3), (s32)I(4), I(5))); return r; }
static PPRet t_free_blocks(const PPArg *a) { RET0; r.i = (u32)tr("osPfsFreeBlocks", a, 2, pf_free_blocks(I(0), I(1))); return r; }
static PPRet t_checker(const PPArg *a)     { RET0; r.i = (u32)tr("osPfsChecker", a, 1, pf_checker(I(0))); return r; }
static PPRet t_corrupted_init(const PPArg *a) { RET0; r.i = (u32)pf_corrupted_init(I(0), I(1)); return r; }
static PPRet t_corrupted(const PPArg *a)   { RET0; r.i = (u32)pf_corrupted(I(0), (u16)I(1), I(2)); return r; }
static PPRet t_get_status(const PPArg *a)  { RET0; r.i = (u32)pf_get_status(I(0), (s32)I(1)); return r; }
static PPRet t_req_one(const PPArg *a)     { RET0; pf_request_one((s32)I(0), (u8)I(1)); return r; }
static PPRet t_get_one(const PPArg *a)     { RET0; pf_get_one((s32)I(0), I(1)); return r; }
static PPRet t_select_bank(const PPArg *a) { RET0; r.i = (u32)pf_select_bank(I(0), (u8)I(1)); return r; }
static PPRet t_ram_read(const PPArg *a)    { RET0; r.i = (u32)pf_ram_read(I(0), (s32)I(1), (u16)I(2), I(3)); return r; }
static PPRet t_ram_write(const PPArg *a)   { RET0; r.i = (u32)pf_ram_write(I(0), (s32)I(1), (u16)I(2), I(3), (s32)I(4)); return r; }
static PPRet t_sumcalc(const PPArg *a)     { RET0; r.i = pf_sumcalc(I(0), (s32)I(1)); return r; }
static PPRet t_id_sum(const PPArg *a)
{
    RET0; u16 c, ic; pf_id_checksum(I(0), &c, &ic); pp_st_u16(I(1), c); pp_st_u16(I(2), ic); return r;
}
static PPRet t_repair_pack(const PPArg *a) { RET0; r.i = (u32)pf_repair_pack_id(I(0), I(1), I(2)); return r; }
static PPRet t_check_pack(const PPArg *a)  { RET0; r.i = (u32)pf_check_pack_id(I(0), I(1)); return r; }
static PPRet t_get_id(const PPArg *a)      { RET0; r.i = (u32)pf_get_id(I(0)); return r; }
static PPRet t_check_id(const PPArg *a)    { RET0; r.i = (u32)pf_check_id(I(0)); return r; }
static PPRet t_rw_inode(const PPArg *a)    { RET0; r.i = (u32)pf_rw_inode(I(0), I(1), (u8)I(2), (u8)I(3)); return r; }
static PPRet t_addr_crc(const PPArg *a)    { RET0; r.i = pf_addr_crc((u16)I(0)); return r; }
static PPRet t_data_crc(const PPArg *a)    { RET0; r.i = pf_data_crc(I(0)); return r; }

/* real libultra names; the decomp's symbol name in the comment */
#define E(nm, ad, sg, rt, fn) static const PPPortInfo bp_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(osPfsInitPak,             0x80009C10u, "iii",     'i', t_init_pak)        /* osPfsInitPak */
E(__osPfsCheckRamArea,      0x80009E18u, "i",       'i', t_check_ram)       /* __osTimerInterrupt */
E(__osMotorAccess,          0x80009F20u, "ii",      'i', t_motor_access)    /* osMotorInit */
E(_MakeMotorData,           0x8000A088u, "ii",      'v', t_make_motor)      /* __osMotorAccess */
E(osMotorInit,              0x8000A194u, "iii",     'i', t_motor_init)      /* osMotorStart */
E(osPfsRepairId,            0x8000A2F0u, "i",       'i', t_repair_id)       /* osMotorStop */
E(osPfsFindFile,            0x8000A350u, "iiiiii",  'i', t_find_file)       /* osPfsAllocate */
E(osPfsFileState,           0x8000A520u, "iii",     'i', t_file_state)      /* osPfsDeleteFile */
E(osPfsDeleteFile,          0x8000A700u, "iiiii",   'i', t_delete_file)     /* osPfsRename */
E(__osPfsReleasePages,      0x8000A8D8u, "iiiii",   'i', t_release)         /* osPfsFindFile */
E(osPfsAllocateFile,        0x8000A970u, "iiiiiii", 'i', t_alloc_file)      /* osPfsReadWriteFile */
E(__osPfsDeclearPage,       0x8000ACA4u, "iiiiiii", 'i', t_declear)         /* __osPfsDeclearPage */
E(__osPfsGetNextPage,       0x8000ADF0u, "iiii",    'i', t_next_page)       /* osPfsGetFileStat */
E(osPfsReadWriteFile,       0x8000AEC4u, "iiiiii",  'i', t_rw_file)         /* osPfsGetFileSize */
E(osPfsFreeBlocks,          0x8000B240u, "ii",      'i', t_free_blocks)     /* osPfsFreeBlocks */
E(osPfsChecker,             0x8000B3E0u, "i",       'i', t_checker)         /* osPfsChecker */
E(corrupted_init,           0x8000B918u, "ii",      'i', t_corrupted_init)  /* __osPfsCheckPages */
E(corrupted,                0x8000BBF0u, "iii",     'i', t_corrupted)       /* __osPfsPageCheck */
E(__osPfsGetStatus,         0x8000E620u, "ii",      'i', t_get_status)      /* osContStartReadData */
E(__osPfsRequestOneChannel, 0x8000E6F0u, "ii",      'v', t_req_one)         /* __osContBuildRequest */
E(__osPfsGetOneChannelData, 0x8000E7B4u, "ii",      'v', t_get_one)         /* __osContParseResponse */
E(__osPfsSelectBank,        0x8000E850u, "ii",      'i', t_select_bank)     /* __osPfsSelectBank */
E(__osContRamRead,          0x8000E8D0u, "iiii",    'i', t_ram_read)        /* __osContRamRead */
E(__osSumcalc,              0x8000EB00u, "ii",      'i', t_sumcalc)         /* __osSumcalc */
E(__osIdCheckSum,           0x8000EB74u, "iii",     'i', t_id_sum)          /* __osIdCheckSum */
E(__osRepairPackId,         0x8000EC70u, "iii",     'i', t_repair_pack)     /* __osRepairId */
E(__osCheckPackId,          0x8000EFC0u, "ii",      'i', t_check_pack)      /* __osCheckId */
E(__osGetId,                0x8000F124u, "i",       'i', t_get_id)          /* __osGetId */
E(__osCheckId,              0x8000F2D0u, "i",       'i', t_check_id)        /* osPfsReadWriteFile_pages */
E(__osPfsRWInode,           0x8000F3A4u, "iiii",    'i', t_rw_inode)        /* __osPfsRWInode */
E(__osContRamWrite,         0x8000F680u, "iiiii",   'i', t_ram_write)       /* __osContRamWrite */
E(__osContAddressCrc,       0x8000F9F0u, "i",       'i', t_addr_crc)        /* __osContAddressCrc */
E(__osContDataCrc,          0x8000FAC0u, "i",       'i', t_data_crc)        /* __osContDataCrc */
#undef E

static const PPPortInfo *const g_pfs[] = {
    &bp_osPfsInitPak, &bp___osPfsCheckRamArea, &bp___osMotorAccess, &bp__MakeMotorData, &bp_osMotorInit,
    &bp_osPfsRepairId, &bp_osPfsFindFile, &bp_osPfsFileState, &bp_osPfsDeleteFile, &bp___osPfsReleasePages,
    &bp_osPfsAllocateFile, &bp___osPfsDeclearPage, &bp___osPfsGetNextPage, &bp_osPfsReadWriteFile,
    &bp_osPfsFreeBlocks, &bp_osPfsChecker, &bp_corrupted_init, &bp_corrupted, &bp___osPfsGetStatus,
    &bp___osPfsRequestOneChannel, &bp___osPfsGetOneChannelData, &bp___osPfsSelectBank, &bp___osContRamRead,
    &bp___osSumcalc, &bp___osIdCheckSum, &bp___osRepairPackId, &bp___osCheckPackId, &bp___osGetId,
    &bp___osCheckId, &bp___osPfsRWInode, &bp___osContRamWrite, &bp___osContAddressCrc, &bp___osContDataCrc,
    NULL
};
const PPPortInfo *const *boot_pfs_entries(void) { return g_pfs; }
