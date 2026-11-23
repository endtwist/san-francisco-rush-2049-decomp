/*
 * boot_pfs_rom — the Controller Pak library of boot_pfs.c at the ROM's addresses, and its kernel port.
 *
 * boot_pfs.c is typed: OSPfs *, OSMesgQueue *, byte buffers. The game's callers still pass N64 addresses (the registry calls of
 * rom_calls.h: osPfsInitPak ... osMotorInit take the address of the OSPfs inside the pak record, of the message queue and of
 * their buffers), and the emulated kernel (boot_os.c, boot_libultra.c) still keeps its queues and the PIF at RDRAM addresses.
 * This file is the seam between the two, and nothing else of the library lives here:
 *
 *   - the entry points of the registry (one per ROM address of the library, the hand tier of boot_install): each reads the
 *     OSPfs / buffers its arguments name into native objects, calls the typed function, and writes back what the call changed
 *   - the port of boot_pfs.h on the emulated kernel: the SI access queue and the PIF DMA (registry calls), osRecvMesg on the pak's
 *     queue, osGetCount, the shared __osContLastCmd, and the PIF buffers of the pak code at their ROM addresses
 *     (__osPfsPifRam 0x80037F60, __osMotorPifBuf 0x80037B30) as the DMA source / target
 *
 * It goes when the callers of osPfsInitPak / osPfsFileState / osPfsFreeBlocks / osPfsDeleteFile / osPfsReadWriteFile /
 * osPfsAllocateFile / osPfsRepairId / osMotorInit / __osMotorAccess call the typed functions of boot_pfs.h with an OSPfs object
 * and a typed OSMesgQueue, and the kernel objects are typed (the registry itself is deleted with rom_calls.h).
 *
 * ROM: none (C helper)
 */
#include "boot.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "boot_pfs.h"
#include "boot_libultra.h"
#include "rom_calls.h"
#include "state.h"
#include "records.h"

/* rom_calls.h names the library's functions as registry calls; here the names are the typed functions */
#undef osPfsInitPak
#undef osPfsFileState
#undef osPfsDeleteFile
#undef osPfsAllocateFile
#undef osPfsReadWriteFile
#undef osPfsFreeBlocks
#undef osPfsRepairId
#undef osMotorInit
#undef __osMotorAccess

#define PFSBUF    0x80037F60u
#define MOTORBUF  0x80037B30u
#define PIFRAM    0x80037AA0u               /* __osContPifRam: the controller code's PIF block */
#define SIQUEUE   0x80037C98u               /* the SI access queue (buffer 0x80037C90) */
#define EEPROMQ   0x80037B08u               /* the eeprom timer queue (buffer 0x80037B20) */
#define SI_EVENT_QUEUE 0x80035458u          /* the SI event queue the game's controller, pak and rumble code pass */

/* ================= the kernel port on the emulated kernel ================= */
/* The emulated kernel names a queue by its RDRAM address; the typed OSPfs holds an OSMesgQueue *. One host object stands for each
 * queue address the game gives (the SI event queue is one). */
enum { QUEUE_SLOTS = 16 };
static struct { OSMesgQueue obj; u32 addr; } g_queue[QUEUE_SLOTS];
static int g_queues;

OSMesgQueue *kport_queue_of(u32 addr)
{
    if (addr == 0) return NULL;
    for (int i = 0; i < g_queues; i++) if (g_queue[i].addr == addr) return &g_queue[i].obj;
    if (g_queues == QUEUE_SLOTS) { fprintf(stderr, "boot_pfs: more than %d message queues\n", QUEUE_SLOTS); abort(); }
    g_queue[g_queues].addr = addr;
    return &g_queue[g_queues++].obj;
}
u32 kport_queue_addr(const OSMesgQueue *q)
{
    for (int i = 0; i < g_queues; i++) if (&g_queue[i].obj == q) return g_queue[i].addr;
    return 0;
}
OSMesgQueue *pfs_si_queue(void) { return kport_queue_of(SI_EVENT_QUEUE); }
u32 pfs_queue_word(const OSMesgQueue *mq) { return kport_queue_addr(mq); }
OSMesgQueue *pfs_queue_from_word(u32 word) { return kport_queue_of(word); }

void kport_si_queue_create(void)
{
    rom_osCreateMesgQueue(SIQUEUE, 0x80037C90u, 1);
    rom_osSendMesg(SIQUEUE, 0, 0);
}
void kport_si_queue_take(void) { rom_osRecvMesg(SIQUEUE, 0, 1); }
void kport_si_queue_give(void) { rom_osSendMesg(SIQUEUE, 0, 0); }
void kport_eeprom_queue_create(void) { rom_osCreateMesgQueue(EEPROMQ, 0x80037B20u, 1); }

void kport_pif_mirror(const uint8_t pif[64])
{
    for (u32 i = 0; i < 64; i++) pp_st_u8(PIFRAM + i, pif[i]);
}
s32 kport_si_dma(int dir, uint8_t pif[64])
{
    s32 ret;
    if (dir == 1) kport_pif_mirror(pif);
    ret = (s32)__osSiRawStartDma((u32)dir, PIFRAM);
    if (dir == 0) for (u32 i = 0; i < 64; i++) pif[i] = pp_ld_u8(PIFRAM + i);
    return ret;
}
void kport_wait_si(OSMesgQueue *mq) { rom_osRecvMesg(kport_queue_addr(mq), 0, 1); }
u64 kport_get_time(void) { return rom_osGetTime(); }
u32 kport_count(void) { return rom_osGetCount(); }
void kport_set_compare(u32 value) { __osSetCompare(value); }
void kport_send_mesg(OSMesgQueue *mq, u32 msg) { rom_osSendMesg(kport_queue_addr(mq), msg, 0); }

/* osContInit before its 500 ms deadline: a queue and a timer of the emulated kernel (the frame holds the queue, its message slot and the
 * timer's slot), the call blocks on the queue until the timer's message arrives */
void kport_power_on_wait(u64 counts)
{
    PP_FRAME_ROM(fp, 0x70);
    OSTimer timer;
    OSMesgQueue *queue = kport_queue_of(fp + 0x28);

    rom_osCreateMesgQueue(fp + 0x28, fp + 0x6C, 1);
    bl_set_timer(&timer, counts, 0, queue, fp + 0x6C);
    rom_osRecvMesg(fp + 0x28, fp + 0x6C, 1);
}

static u32 pif_address(int buffer)
{
    return buffer == PFS_PIF_PAK ? PFSBUF : MOTORBUF + (u32)(buffer - PFS_PIF_MOTOR0) * 64u;
}

void pfs_port_si_access_get(void) { bl_si_get_access(); }
void pfs_port_si_access_release(void) { bl_si_rel_access(); }
void pfs_port_pif_write(int buffer, const uint8_t pif[64])
{
    u32 a = pif_address(buffer);
    for (u32 i = 0; i < 64; i++) pp_st_u8(a + i, pif[i]);
    __osSiRawStartDma(1, a);
}
void pfs_port_pif_read(int buffer, uint8_t pif[64])
{
    u32 a = pif_address(buffer);
    __osSiRawStartDma(0, a);
    for (u32 i = 0; i < 64; i++) pif[i] = pp_ld_u8(a + i);
}
void pfs_port_queue_wait(OSMesgQueue *mq) { kport_wait_si(mq); }
uint32_t pfs_port_count(void) { return kport_count(); }

#define queue_of kport_queue_of
#define queue_addr kport_queue_addr

/* ================= reading and writing the objects the addresses name ================= */
/* OSPfs: status +0, queue +4, channel +8, id[32] +0xC, label[32] +0x2C, version +0x4C, dir_size +0x50, inode_table +0x54,
 * minode_table +0x58, dir_table +0x5C, inode_start_page +0x60, banks +0x64, activebank +0x65 */
typedef struct PfsView { u32 addr; OSPfs before, now; } PfsView;

static void ld_bytes(u32 a, uint8_t *dst, u32 n) { for (u32 i = 0; i < n; i++) dst[i] = pp_ld_u8(a + i); }
static void st_bytes(u32 a, const uint8_t *src, u32 n) { for (u32 i = 0; i < n; i++) pp_st_u8(a + i, src[i]); }
static void st_bytes_changed(u32 a, const uint8_t *was, const uint8_t *now, u32 n)
{
    for (u32 i = 0; i < n; i++) if (was[i] != now[i]) pp_st_u8(a + i, now[i]);
}

static void pfs_open(PfsView *v, u32 a)
{
    OSPfs *p = &v->now;
    v->addr = a;
    p->status = pp_ld_s32(a + 0x00);
    p->queue = queue_of(pp_ld_u32(a + 0x04));
    p->channel = pp_ld_s32(a + 0x08);
    ld_bytes(a + 0x0C, p->id, 32);
    ld_bytes(a + 0x2C, p->label, 32);
    p->version = pp_ld_s32(a + 0x4C);
    p->dir_size = pp_ld_s32(a + 0x50);
    p->inode_table = pp_ld_s32(a + 0x54);
    p->minode_table = pp_ld_s32(a + 0x58);
    p->dir_table = pp_ld_s32(a + 0x5C);
    p->inode_start_page = pp_ld_s32(a + 0x60);
    p->banks = pp_ld_u8(a + 0x64);
    p->activebank = pp_ld_u8(a + 0x65);
    v->before = *p;
}
/* writes back the members the call changed */
static void pfs_close(PfsView *v)
{
    const OSPfs *was = &v->before, *p = &v->now;
    u32 a = v->addr;
    if (p->status != was->status) pp_st_s32(a + 0x00, p->status);
    if (p->queue != was->queue) pp_st_u32(a + 0x04, queue_addr(p->queue));
    if (p->channel != was->channel) STR(PakState_12, a, channel, p->channel);
    st_bytes_changed(a + 0x0C, was->id, p->id, 32);
    st_bytes_changed(a + 0x2C, was->label, p->label, 32);
    if (p->version != was->version) pp_st_s32(a + 0x4C, p->version);
    if (p->dir_size != was->dir_size) STR(PakState_12, a, dirsize, p->dir_size);
    if (p->inode_table != was->inode_table) STR(PakState_12, a, inode, p->inode_table);
    if (p->minode_table != was->minode_table) STR(PakState_12, a, minode, p->minode_table);
    if (p->dir_table != was->dir_table) STR(PakState_12, a, dirtab, p->dir_table);
    if (p->inode_start_page != was->inode_start_page) STR(PakState_12, a, istart, p->inode_start_page);
    if (p->banks != was->banks) STR(PakState_12, a, banks, p->banks);
    if (p->activebank != was->activebank) STR(PakState_12, a, active_bank, p->activebank);
}

static void inode_open(u32 a, PfsInode *ino) { for (u32 j = 0; j < 128; j++) ino->page[j] = pp_ld_u16(a + 2u * j); }
static void inode_close(u32 a, const PfsInode *ino) { for (u32 j = 0; j < 128; j++) pp_st_u16(a + 2u * j, ino->page[j]); }

/* __OSInodeCache: inode +0, bank +0x100, map[256] +0x101 */
static void cache_open(u32 a, PfsInodeCache *c)
{
    inode_open(a, &c->inode);
    c->bank = pp_ld_u8(a + 0x100);
    ld_bytes(a + 0x101, c->map, 256);
}
static void cache_close(u32 a, const PfsInodeCache *c)
{
    inode_close(a, &c->inode);
    pp_st_u8(a + 0x100, c->bank);
    st_bytes(a + 0x101, c->map, 256);
}

/* ================= the registry entries ================= */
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

static PPRet t_init_pak(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(1));
    s32 ret = osPfsInitPak(queue_of(I(0)), &v.now, (s32)I(2));
    pfs_close(&v);
    r.i = (u32)tr("osPfsInitPak", a, 3, ret); return r;
}
static PPRet t_check_ram(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    r.i = (u32)pfs_check_ram_area(&v.now);
    pfs_close(&v); return r;
}
static PPRet t_motor_access(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    s32 ret = __osMotorAccess(&v.now, (s32)I(1));
    pfs_close(&v);
    r.i = (u32)tr("__osMotorAccess", a, 2, ret); return r;
}
static PPRet t_make_motor(const PPArg *a)
{   /* the block at a1 (a motor PIF buffer: 64 bytes) */
    RET0; uint8_t was[64], now[64];
    ld_bytes(I(1), was, 64); memcpy(now, was, 64);
    pfs_make_motor_data((s32)I(0), now);
    st_bytes_changed(I(1), was, now, 64); return r;
}
static PPRet t_motor_init(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(1));
    s32 ret = osMotorInit(queue_of(I(0)), &v.now, (s32)I(2));
    pfs_close(&v);
    r.i = (u32)tr("osMotorInit", a, 3, ret); return r;
}
static PPRet t_repair_id(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    s32 ret = osPfsRepairId(&v.now);
    pfs_close(&v);
    r.i = (u32)tr("osPfsRepairId", a, 1, ret); return r;
}
static PPRet t_find_file(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    uint8_t name[16], ext[4];
    int32_t file_no = pp_ld_s32(I(5));
    if (I(3)) ld_bytes(I(3), name, 16);
    if (I(4)) ld_bytes(I(4), ext, 4);
    s32 ret = osPfsFindFile(&v.now, (u16)I(1), I(2), I(3) ? name : NULL, I(4) ? ext : NULL, &file_no);
    pfs_close(&v);
    pp_st_s32(I(5), file_no);
    r.i = (u32)tr("osPfsFindFile", a, 6, ret); return r;
}
static PPRet t_file_state(const PPArg *a)
{   /* OSPfsState: file_size +0, game_code +4, company_code +8, ext_name[4] +0xA, game_name[16] +0xE */
    RET0; PfsView v; pfs_open(&v, I(0));
    u32 sa = I(2);
    OSPfsState was, now;
    memset(&was, 0, sizeof was);
    was.file_size = pp_ld_u32(sa + 0); was.game_code = pp_ld_u32(sa + 4); was.company_code = pp_ld_u16(sa + 8);
    ld_bytes(sa + 0xA, (uint8_t *)was.ext_name, 4); ld_bytes(sa + 0xE, (uint8_t *)was.game_name, 16);
    now = was;
    s32 ret = osPfsFileState(&v.now, (s32)I(1), &now);
    pfs_close(&v);
    if (now.file_size != was.file_size) pp_st_u32(sa + 0, now.file_size);
    if (now.game_code != was.game_code) pp_st_u32(sa + 4, now.game_code);
    if (now.company_code != was.company_code) pp_st_u16(sa + 8, now.company_code);
    st_bytes_changed(sa + 0xA, (const uint8_t *)was.ext_name, (const uint8_t *)now.ext_name, 4);
    st_bytes_changed(sa + 0xE, (const uint8_t *)was.game_name, (const uint8_t *)now.game_name, 16);
    r.i = (u32)tr("osPfsFileState", a, 3, ret); return r;
}
static PPRet t_delete_file(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    uint8_t name[16], ext[4];
    if (I(3)) ld_bytes(I(3), name, 16);
    if (I(4)) ld_bytes(I(4), ext, 4);
    s32 ret = osPfsDeleteFile(&v.now, (u16)I(1), I(2), I(3) ? name : NULL, I(4) ? ext : NULL);
    pfs_close(&v);
    r.i = (u32)tr("osPfsDeleteFile", a, 5, ret); return r;
}
static PPRet t_release(const PPArg *a)
{   /* last_page: a pointer to an __OSInodeUnit */
    RET0; PfsView v; pfs_open(&v, I(0));
    PfsInode ino; inode_open(I(1), &ino);
    uint16_t lp = 0;
    r.i = (u32)pfs_release_pages(&v.now, &ino, (u8)I(2), (u8)I(3), &lp);
    pfs_close(&v); inode_close(I(1), &ino); pp_st_u16(I(4), lp); return r;
}
static PPRet t_alloc_file(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    uint8_t name[16], ext[4];
    int32_t file_no = pp_ld_s32(I(6));
    if (I(3)) ld_bytes(I(3), name, 16);
    if (I(4)) ld_bytes(I(4), ext, 4);
    s32 ret = osPfsAllocateFile(&v.now, (u16)I(1), I(2), I(3) ? name : NULL, I(4) ? ext : NULL, (s32)I(5), &file_no);
    pfs_close(&v);
    pp_st_s32(I(6), file_no);
    r.i = (u32)tr("osPfsAllocateFile", a, 7, ret); return r;
}
static PPRet t_declear(const PPArg *a)
{   /* (pfs, inode, pages, *first_page, bank, *decleared, *last_page): int pointers */
    RET0; PfsView v; pfs_open(&v, I(0));
    PfsInode ino; inode_open(I(1), &ino);
    int32_t first = pp_ld_s32(I(3)), d = pp_ld_s32(I(5)), lp = pp_ld_s32(I(6));
    r.i = (u32)pfs_declear_page(&v.now, &ino, (int32_t)I(2), &first, (u8)I(4), &d, &lp);
    pfs_close(&v); inode_close(I(1), &ino);
    pp_st_s32(I(3), first);
    if (first != -1) { pp_st_s32(I(5), d); pp_st_s32(I(6), lp); }
    return r;
}
static PPRet t_next_page(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    PfsInode ino; inode_open(I(2), &ino);
    uint8_t b = pp_ld_u8(I(1)); uint16_t pg = pp_ld_u16(I(3));
    r.i = (u32)pfs_get_next_page(&v.now, &b, &ino, &pg);
    pfs_close(&v); inode_close(I(2), &ino);
    pp_st_u8(I(1), b); pp_st_u16(I(3), pg); return r;
}
static PPRet t_rw_file(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    s32 size = (s32)I(4);
    uint8_t *buf = malloc(size > 0 ? (size_t)size : 1);
    if (!buf) { fprintf(stderr, "boot_pfs: out of memory\n"); abort(); }
    if (size > 0) ld_bytes(I(5), buf, (u32)size);
    s32 ret = osPfsReadWriteFile(&v.now, (s32)I(1), (u8)I(2), (s32)I(3), size, buf);
    pfs_close(&v);
    if (size > 0 && (u8)I(2) == PFS_READ) st_bytes(I(5), buf, (u32)size);
    free(buf);
    r.i = (u32)tr("osPfsReadWriteFile", a, 6, ret); return r;
}
static PPRet t_free_blocks(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    int32_t bytes = pp_ld_s32(I(1));
    s32 ret = osPfsFreeBlocks(&v.now, &bytes);
    pfs_close(&v);
    pp_st_s32(I(1), bytes);
    r.i = (u32)tr("osPfsFreeBlocks", a, 2, ret); return r;
}
static PPRet t_checker(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    s32 ret = osPfsChecker(&v.now);
    pfs_close(&v);
    r.i = (u32)tr("osPfsChecker", a, 1, ret); return r;
}
static PPRet t_corrupted_init(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    PfsInodeCache c; cache_open(I(1), &c);
    r.i = (u32)pfs_corrupted_init(&v.now, &c);
    pfs_close(&v); cache_close(I(1), &c); return r;
}
static PPRet t_corrupted(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    PfsInodeCache c; cache_open(I(2), &c);
    r.i = (u32)pfs_corrupted(&v.now, (u16)I(1), &c);
    pfs_close(&v); cache_close(I(2), &c); return r;
}
static PPRet t_get_status(const PPArg *a) { RET0; r.i = (u32)pfs_get_status(queue_of(I(0)), (s32)I(1)); return r; }
static PPRet t_req_one(const PPArg *a)
{
    RET0;
    if (I(0) < PFS_CHANNELS) pfs_request_one((s32)I(0), (u8)I(1));
    return r;
}
static PPRet t_get_one(const PPArg *a)
{   /* OSContStatus: type +0, status +2, errnum +3 */
    RET0;
    if ((s32)I(0) < 56) {
        OSContStatus d;
        d.type = pp_ld_u16(I(1)); d.status = pp_ld_u8(I(1) + 2); d.errnum = pp_ld_u8(I(1) + 3);
        OSContStatus was = d;
        pfs_get_one((s32)I(0), &d);
        if (d.type != was.type) pp_st_u16(I(1), d.type);
        if (d.status != was.status) pp_st_u8(I(1) + 2, d.status);
        if (d.errnum != was.errnum) pp_st_u8(I(1) + 3, d.errnum);
    }
    return r;
}
static PPRet t_select_bank(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    r.i = (u32)pfs_select_bank(&v.now, (u8)I(1));
    pfs_close(&v); return r;
}
static PPRet t_ram_read(const PPArg *a)
{
    RET0; uint8_t blk[32];
    ld_bytes(I(3), blk, 32);
    r.i = (u32)pfs_ram_read(queue_of(I(0)), (s32)I(1), (u16)I(2), blk);
    st_bytes(I(3), blk, 32); return r;
}
static PPRet t_ram_write(const PPArg *a)
{
    RET0; uint8_t blk[32];
    ld_bytes(I(3), blk, 32);
    r.i = (u32)pfs_ram_write(queue_of(I(0)), (s32)I(1), (u16)I(2), blk, (s32)I(4)); return r;
}
static PPRet t_sumcalc(const PPArg *a)
{
    RET0; s32 n = (s32)I(1);
    uint8_t *buf = malloc(n > 0 ? (size_t)n : 1);
    if (!buf) { fprintf(stderr, "boot_pfs: out of memory\n"); abort(); }
    if (n > 0) ld_bytes(I(0), buf, (u32)n);
    r.i = pfs_sumcalc(buf, n);
    free(buf); return r;
}
static PPRet t_id_sum(const PPArg *a)
{
    RET0; uint8_t id[32] = { 0 }; uint16_t c, ic;
    ld_bytes(I(0), id, 28);
    pfs_id_checksum(id, &c, &ic); pp_st_u16(I(1), c); pp_st_u16(I(2), ic); return r;
}
static PPRet t_repair_pack(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    uint8_t bad[32], newid[32];
    ld_bytes(I(1), bad, 32); ld_bytes(I(2), newid, 32);
    r.i = (u32)pfs_repair_pack_id(&v.now, bad, newid);
    pfs_close(&v); st_bytes(I(2), newid, 32); return r;
}
static PPRet t_check_pack(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    uint8_t temp[32];
    ld_bytes(I(1), temp, 32);
    r.i = (u32)pfs_check_pack_id(&v.now, temp);
    pfs_close(&v); st_bytes(I(1), temp, 32); return r;
}
static PPRet t_get_id(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    r.i = (u32)pfs_get_id(&v.now);
    pfs_close(&v); return r;
}
static PPRet t_check_id(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    r.i = (u32)pfs_check_id(&v.now);
    pfs_close(&v); return r;
}
static PPRet t_rw_inode(const PPArg *a)
{
    RET0; PfsView v; pfs_open(&v, I(0));
    PfsInode ino; inode_open(I(1), &ino);
    r.i = (u32)pfs_rw_inode(&v.now, &ino, (u8)I(2), (u8)I(3));
    pfs_close(&v); inode_close(I(1), &ino); return r;
}
static PPRet t_addr_crc(const PPArg *a) { RET0; r.i = pfs_address_crc((u16)I(0)); return r; }
static PPRet t_data_crc(const PPArg *a)
{
    RET0; uint8_t blk[32];
    ld_bytes(I(0), blk, 32);
    r.i = pfs_data_crc(blk); return r;
}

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
