/*
 * nat_cont.c -- the controllers, the rumble sink and the Controller Pak of the platform layer (see nat_platform.h), on host memory.
 * The kernel (threads, message queues, events, the clock and the hardware time) is nat_platform.c; the video, RSP, PI and SI devices
 * are nat_hw.c. This file is the part of the platform that the Controller Pak lane (game/boot/boot_libultra.c, boot_pfs_rom.c)
 * defines under the same names in the production build, so the production library does not link it; the platform test does.
 */
#include "native/nat_platform.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================== controllers and rumble */
static struct { int present, pak, rumble; } s_cont[MAXCONTROLLERS];

void nat_cont_attach(int channel, int present, int pak, int rumble)
{
    if (channel < 0 || channel >= MAXCONTROLLERS) return;
    s_cont[channel].present = present;
    s_cont[channel].pak = pak && !rumble;       /* one device in the slot: a rumble pak or a memory pak */
    s_cont[channel].rumble = rumble;
    if (!present) { s_cont[channel].pak = s_cont[channel].rumble = 0; }
}

int32_t osContInit(OSMesgQueue *mq, uint8_t *bitpattern, OSContStatus *status)
{
    (void)mq;
    uint8_t bits = 0;
    for (int i = 0; i < MAXCONTROLLERS; i++) {
        if (s_cont[i].present) bits |= (uint8_t)(1u << i);
        if (status) {
            status[i].type = s_cont[i].present ? CONT_TYPE_NORMAL : 0;
            status[i].status = (uint8_t)((s_cont[i].pak || s_cont[i].rumble) ? CONT_CARD_ON : 0);
            status[i].errnum = s_cont[i].present ? 0 : CONT_NO_RESPONSE_ERROR;
        }
    }
    if (bitpattern) *bitpattern = bits;
    return 0;
}

static NatRumbleSink s_sink;
static void *s_sink_ud;
static NatRumbleEvent s_rlog[NAT_RUMBLE_LOG];
static int s_rlog_n;
static unsigned s_rlog_total;

void nat_rumble_set_sink(NatRumbleSink fn, void *ud) { s_sink = fn; s_sink_ud = ud; }
void nat_rumble_clear(void) { s_rlog_n = 0; s_rlog_total = 0; }
int nat_rumble_log(NatRumbleEvent *out, int max)
{
    int n = s_rlog_n < max ? s_rlog_n : max;
    for (int i = 0; i < n; i++) out[i] = s_rlog[i];
    return n;
}

int32_t osMotorInit(OSMesgQueue *mq, OSPfs *pfs, int32_t channel)
{
    if (channel < 0 || channel >= MAXCONTROLLERS || !s_cont[channel].present) return PFS_ERR_NOPACK;
    if (s_cont[channel].pak) return PFS_ERR_DEVICE;
    if (!s_cont[channel].rumble) return PFS_ERR_NOPACK;
    pfs->queue = mq;
    pfs->channel = channel;
    pfs->status |= PFS_MOTOR_INITIALIZED;
    return 0;
}

int32_t __osMotorAccess(OSPfs *pfs, int32_t flag)
{
    if (!(pfs->status & PFS_MOTOR_INITIALIZED)) return PFS_ERR_INVALID;
    if (pfs->channel < 0 || pfs->channel >= MAXCONTROLLERS || !s_cont[pfs->channel].rumble) return PFS_ERR_NOPACK;
    NatRumbleEvent ev = { pfs->channel, flag };
    if (s_rlog_n < NAT_RUMBLE_LOG) s_rlog[s_rlog_n++] = ev;
    s_rlog_total++;
    if (s_sink) s_sink(pfs->channel, flag != 0, s_sink_ud);
    return 0;
}

/* ======================================================================== Controller Pak
 * 32 KB, 128 pages of 256 bytes:  page 0 id block, page 1 inode table (128 big-endian u16: next page, 1 = last page of the file,
 * 3 = free), page 2 its backup, pages 3-4 the directory (16 entries of 32 bytes: game code, company code, start page, status,
 * data sum, ext name, game name), pages 5.. the file data (123 pages). */
#define PAK_BYTES (PFS_PAGES * PFS_PAGE_SIZE)
#define PAK_FREE 3u
#define PAK_EOF 1u
#define DIR_ENTRY 32
static uint8_t *s_pak[MAXCONTROLLERS];

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }

static uint8_t *inode(uint8_t *img) { return img + 1 * PFS_PAGE_SIZE; }
static uint8_t *inode_bak(uint8_t *img) { return img + 2 * PFS_PAGE_SIZE; }
static uint8_t *dir(uint8_t *img, int i) { return img + 3 * PFS_PAGE_SIZE + i * DIR_ENTRY; }
static uint16_t inode_get(uint8_t *img, int page) { return rd16(inode(img) + 2 * page); }
static void inode_set(uint8_t *img, int page, uint16_t v) { wr16(inode(img) + 2 * page, v); wr16(inode_bak(img) + 2 * page, v); }
static int dir_used(uint8_t *img, int i) { return dir(img, i)[8] != 0; }

int nat_pak_attach(int channel, int present)
{
    if (channel < 0 || channel >= MAXCONTROLLERS) return -1;
    free(s_pak[channel]);
    s_pak[channel] = NULL;
    if (present) {
        s_pak[channel] = (uint8_t *)calloc(1, PAK_BYTES);
        if (!s_pak[channel]) return -1;
        s_cont[channel].present = 1;
        s_cont[channel].pak = 1;
        s_cont[channel].rumble = 0;
    } else {
        s_cont[channel].pak = 0;
    }
    return 0;
}

const uint8_t *nat_pak_image(int channel) { return channel >= 0 && channel < MAXCONTROLLERS ? s_pak[channel] : NULL; }

int nat_pak_save(int channel, const char *path)
{
    if (!nat_pak_image(channel)) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    size_t n = fwrite(s_pak[channel], 1, PAK_BYTES, f);
    int rc = fclose(f);
    return n == PAK_BYTES && rc == 0 ? 0 : -1;
}

int nat_pak_load(int channel, const char *path)
{
    if (channel < 0 || channel >= MAXCONTROLLERS) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    uint8_t *img = (uint8_t *)malloc(PAK_BYTES);
    if (!img || fread(img, 1, PAK_BYTES, f) != PAK_BYTES) { free(img); fclose(f); return -1; }
    fclose(f);
    free(s_pak[channel]);
    s_pak[channel] = img;
    s_cont[channel].present = 1;
    s_cont[channel].pak = 1;
    s_cont[channel].rumble = 0;
    return 0;
}

static const uint8_t ID_MAGIC[4] = { 'R', 'S', 'H', 'P' };
static int id_valid(const uint8_t *img)
{
    if (memcmp(img, ID_MAGIC, 4) != 0) return 0;
    uint16_t sum = 0;
    for (int i = 0; i < 6; i++) sum = (uint16_t)(sum + img[i]);
    return rd16(img + 6) == sum && rd16(img + 8) == (uint16_t)~sum;
}
static void format_pak(uint8_t *img)
{
    memset(img, 0, PAK_BYTES);
    memcpy(img, ID_MAGIC, 4);
    img[4] = 1;                                     /* version */
    img[5] = 1;                                     /* banks */
    uint16_t sum = 0;
    for (int i = 0; i < 6; i++) sum = (uint16_t)(sum + img[i]);
    wr16(img + 6, sum);
    wr16(img + 8, (uint16_t)~sum);
    for (int p = PFS_FIRST_DATA_PAGE; p < PFS_PAGES; p++) inode_set(img, p, PAK_FREE);
}

static uint8_t *pak_of(OSPfs *pfs)
{
    if (!pfs || pfs->channel < 0 || pfs->channel >= MAXCONTROLLERS) return NULL;
    return s_pak[pfs->channel];
}

int32_t osPfsInitPak(OSMesgQueue *mq, OSPfs *pfs, int32_t channel)
{
    if (channel < 0 || channel >= MAXCONTROLLERS || !s_cont[channel].present || !s_pak[channel]) return PFS_ERR_NOPACK;
    uint8_t *img = s_pak[channel];
    int fresh = 1;
    for (int i = 0; i < PAK_BYTES; i++) if (img[i]) { fresh = 0; break; }
    pfs->queue = mq;
    pfs->channel = channel;
    pfs->status = 0;
    if (fresh) format_pak(img);                     /* a new pak is formatted on first use */
    if (!id_valid(img)) { pfs->status |= PFS_ID_BROKEN; return PFS_ERR_INCONSISTENT; }
    memcpy(pfs->id, img, 32);
    memset(pfs->label, 0, sizeof pfs->label);
    pfs->version = img[4];
    pfs->banks = img[5];
    pfs->activebank = 0;
    pfs->inode_table = 1;
    pfs->minode_table = 2;
    pfs->dir_table = 3;
    pfs->dir_size = 2;
    pfs->inode_start_page = PFS_FIRST_DATA_PAGE;
    pfs->status |= PFS_INITIALIZED;
    return 0;
}

int32_t osPfsRepairId(OSPfs *pfs)
{
    uint8_t *img = pak_of(pfs);
    if (!img) return PFS_ERR_NOPACK;
    if (!id_valid(img)) {
        uint8_t keep[PAK_BYTES - PFS_PAGE_SIZE];
        memcpy(keep, img + PFS_PAGE_SIZE, sizeof keep);
        format_pak(img);
        memcpy(img + PFS_PAGE_SIZE, keep, sizeof keep);
    }
    pfs->status &= ~PFS_ID_BROKEN;
    memcpy(pfs->id, img, 32);
    pfs->status |= PFS_INITIALIZED;
    return 0;
}

static int32_t check(OSPfs *pfs, uint8_t **img)
{
    *img = pak_of(pfs);
    if (!*img) return PFS_ERR_NOPACK;
    if (!(pfs->status & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    return 0;
}

static int chain_pages(uint8_t *img, int start)
{
    int n = 0;
    for (int p = start; p >= PFS_FIRST_DATA_PAGE && p < PFS_PAGES && n <= PFS_PAGES; ) {
        n++;
        uint16_t nx = inode_get(img, p);
        if (nx == PAK_EOF) return n;
        p = nx;
    }
    return -1;                                      /* broken chain */
}

static int free_pages(uint8_t *img)
{
    int n = 0;
    for (int p = PFS_FIRST_DATA_PAGE; p < PFS_PAGES; p++) if (inode_get(img, p) == PAK_FREE) n++;
    return n;
}

int32_t osPfsFreeBlocks(OSPfs *pfs, int32_t *bytes_not_used)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    *bytes_not_used = free_pages(img) * PFS_PAGE_SIZE;
    return 0;
}

int32_t osPfsFileState(OSPfs *pfs, int32_t file_no, OSPfsState *state)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (file_no < 0 || file_no >= PFS_MAX_FILES || !dir_used(img, file_no)) return PFS_ERR_INVALID;
    const uint8_t *d = dir(img, file_no);
    int pages = chain_pages(img, rd16(d + 6));
    if (pages < 0) return PFS_ERR_INCONSISTENT;
    state->file_size = (uint32_t)pages * PFS_PAGE_SIZE;
    state->game_code = rd32(d);
    state->company_code = rd16(d + 4);
    memcpy(state->ext_name, d + 12, 4);
    memcpy(state->game_name, d + 16, 16);
    return 0;
}

static int find_file(uint8_t *img, uint16_t company, uint32_t game, const uint8_t *game_name, const uint8_t *ext_name)
{
    for (int i = 0; i < PFS_MAX_FILES; i++) {
        const uint8_t *d = dir(img, i);
        if (!d[8]) continue;
        if (rd32(d) != game || rd16(d + 4) != company) continue;
        if (game_name && memcmp(d + 16, game_name, 16) != 0) continue;
        if (ext_name && memcmp(d + 12, ext_name, 4) != 0) continue;
        return i;
    }
    return -1;
}

int32_t osPfsDeleteFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (company_code == 0 || game_code == 0) return PFS_ERR_INVALID;
    int i = find_file(img, company_code, game_code, game_name, ext_name);
    if (i < 0) return PFS_ERR_INVALID;
    uint8_t *d = dir(img, i);
    for (int p = rd16(d + 6), n = 0; p >= PFS_FIRST_DATA_PAGE && p < PFS_PAGES && n < PFS_PAGES; n++) {
        uint16_t nx = inode_get(img, p);
        inode_set(img, p, PAK_FREE);
        if (nx == PAK_EOF) break;
        p = nx;
    }
    memset(d, 0, DIR_ENTRY);
    return 0;
}

int32_t osPfsAllocateFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name,
                          int32_t nbytes, int32_t *file_no)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (company_code == 0 || game_code == 0 || nbytes <= 0) return PFS_ERR_INVALID;
    int existing = find_file(img, company_code, game_code, game_name, ext_name);
    if (existing >= 0) { *file_no = existing; return PFS_ERR_EXIST; }
    int64_t need64 = ((int64_t)nbytes + PFS_PAGE_SIZE - 1) / PFS_PAGE_SIZE;       /* 64 bits: a size near INT_MAX must not overflow */
    int need = need64 > PFS_PAGES ? PFS_PAGES : (int)need64;                      /* more than the pak holds is DATA_FULL below */
    if (need > free_pages(img)) return PFS_DATA_FULL;
    int slot = -1;
    for (int i = 0; i < PFS_MAX_FILES; i++) if (!dir_used(img, i)) { slot = i; break; }
    if (slot < 0) return PFS_DIR_FULL;
    int first = -1, prev = -1;
    for (int p = PFS_FIRST_DATA_PAGE, left = need; p < PFS_PAGES && left; p++) {
        if (inode_get(img, p) != PAK_FREE) continue;
        if (prev >= 0) inode_set(img, prev, (uint16_t)p); else first = p;
        inode_set(img, p, PAK_EOF);                 /* the last page so far; the next allocated page relinks it */
        memset(img + p * PFS_PAGE_SIZE, 0, PFS_PAGE_SIZE);
        prev = p;
        left--;
    }
    uint8_t *d = dir(img, slot);
    memset(d, 0, DIR_ENTRY);
    wr32(d, game_code);
    wr16(d + 4, company_code);
    wr16(d + 6, (uint16_t)first);
    d[8] = 1;
    if (ext_name) memcpy(d + 12, ext_name, 4);
    if (game_name) memcpy(d + 16, game_name, 16);
    *file_no = slot;
    return 0;
}

int32_t osPfsReadWriteFile(OSPfs *pfs, int32_t file_no, uint8_t flag, int32_t offset, int32_t nbytes, uint8_t *buffer)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (file_no < 0 || file_no >= PFS_MAX_FILES || !dir_used(img, file_no)) return PFS_ERR_INVALID;
    if (flag != PFS_READ && flag != PFS_WRITE) return PFS_ERR_INVALID;
    if (offset < 0 || nbytes <= 0 || (offset & 31) || (nbytes & 31) || !buffer) return PFS_ERR_INVALID;
    int pages = chain_pages(img, rd16(dir(img, file_no) + 6));
    if (pages < 0) return PFS_ERR_INCONSISTENT;
    if ((int64_t)offset + nbytes > (int64_t)pages * PFS_PAGE_SIZE) return PFS_ERR_INVALID;
    int page = rd16(dir(img, file_no) + 6);
    for (int skip = offset / PFS_PAGE_SIZE; skip > 0; skip--) page = inode_get(img, page);
    int in_page = offset % PFS_PAGE_SIZE;
    while (nbytes > 0) {
        int n = PFS_PAGE_SIZE - in_page;
        if (n > nbytes) n = nbytes;
        if (flag == PFS_WRITE) memcpy(img + page * PFS_PAGE_SIZE + in_page, buffer, (size_t)n);
        else memcpy(buffer, img + page * PFS_PAGE_SIZE + in_page, (size_t)n);
        buffer += n;
        nbytes -= n;
        in_page = 0;
        if (nbytes > 0) page = inode_get(img, page);
    }
    return 0;
}
