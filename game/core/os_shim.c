/*
 * os_shim — host replacements for the libultra os* calls the game makes.
 *
 * Single-threaded and deterministic: the host shell drives the virtual clock with
 * gc_vi_retrace(). Semantics follow libultra (osSendMesg appends, osJamMesg prepends,
 * osRecvMesg pops the oldest) except that a blocking request that would block returns
 * -1, because no other thread could satisfy it. It also provides event messages,
 * osGetCount/osGetTime derived from the retrace count, PI DMA served from files mapped
 * to ROM ranges (gc_pi_map_file / gc_pi_read / gc_pi_dma_to_rdram, ending in the
 * resources folder, with a loud miss for code that is not shipped) and no-op cache
 * operations.
 *
 * ROM: none (C helper)
 */
#include "core.h"

#include <stdio.h>
#include <stdlib.h>

/* ---- message queues ----------------------------------------------------- */
void osCreateMesgQueue(OSMesgQueue* mq, OSMesg* msg, s32 count)
{
    mq->mtqueue = 0;
    mq->fullqueue = 0;
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = count;
    mq->msg = msg;
}

static void warn_block(const char* op)
{
    static int once[2];
    int i = op[0] == 's' ? 0 : 1;
    if (!once[i]) {
        once[i] = 1;
        fprintf(stderr, "gamecore os_shim: %s with OS_MESG_BLOCK would block forever "
                        "on a single-threaded host; returning -1\n", op);
    }
}

s32 osSendMesg(OSMesgQueue* mq, OSMesg msg, s32 flag)
{
    if (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_BLOCK) warn_block("send");
        return -1;
    }
    s32 last = (mq->first + mq->validCount) % mq->msgCount;
    mq->msg[last] = msg;
    mq->validCount++;
    return 0;
}

s32 osJamMesg(OSMesgQueue* mq, OSMesg msg, s32 flag)
{
    if (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_BLOCK) warn_block("send");
        return -1;
    }
    mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
    mq->msg[mq->first] = msg;
    mq->validCount++;
    return 0;
}

s32 osRecvMesg(OSMesgQueue* mq, OSMesg* msg, s32 flag)
{
    if (mq->validCount == 0) {
        if (flag == OS_MESG_BLOCK) warn_block("recv");
        return -1;
    }
    if (msg) *msg = mq->msg[mq->first];
    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;
    return 0;
}

/* ---- events ------------------------------------------------------------- */
static struct { OSMesgQueue* mq; OSMesg msg; } s_events[OS_NUM_EVENTS];

void osSetEventMesg(OSEvent e, OSMesgQueue* mq, OSMesg m)
{
    if (e >= OS_NUM_EVENTS) gc_fatal("osSetEventMesg: bad event %u", e);
    s_events[e].mq = mq;
    s_events[e].msg = m;
}

void gc_post_event(OSEvent e)
{
    if (e >= OS_NUM_EVENTS) gc_fatal("gc_post_event: bad event %u", e);
    if (s_events[e].mq) osSendMesg(s_events[e].mq, s_events[e].msg, OS_MESG_NOBLOCK);
}

/* ---- VI retrace / clock ------------------------------------------------- */
static OSMesgQueue* s_vi_mq;
static OSMesg s_vi_msg;
static u32 s_vi_every = 1, s_vi_phase = 0, s_vi_count = 0;

void osViSetEvent(OSMesgQueue* mq, OSMesg m, u32 retraceCount)
{
    s_vi_mq = mq;
    s_vi_msg = m;
    s_vi_every = retraceCount ? retraceCount : 1;
    s_vi_phase = 0;
}

void gc_vi_retrace(void)
{
    s_vi_count++;
    gc_post_event(OS_EVENT_VI);
    if (s_vi_mq && ++s_vi_phase >= s_vi_every) {
        s_vi_phase = 0;
        osSendMesg(s_vi_mq, s_vi_msg, OS_MESG_NOBLOCK);
    }
}

u32 gc_vi_count(void) { return s_vi_count; }

/* 46,875,000 / 60 = 781,250 count ticks per NTSC field (exact). */
u32 osGetCount(void) { return s_vi_count * (GC_COUNT_HZ / GC_VI_HZ); }
OSTime osGetTime(void) { return (OSTime)s_vi_count * (GC_COUNT_HZ / GC_VI_HZ); }

/* ---- PI DMA ------------------------------------------------------------- */
#define GC_PI_MAX_REGIONS 256
typedef struct { u32 rom, size, fileOff; char* path; } PiRegion;
static PiRegion s_pi[GC_PI_MAX_REGIONS];
static int s_pi_n = 0;

int gc_pi_map_file(u32 romOff, u32 size, const char* path, u32 fileOff)
{
    if (s_pi_n >= GC_PI_MAX_REGIONS || !path) return -1;
    size_t n = strlen(path) + 1;
    char* p = (char*)malloc(n);
    if (!p) return -1;
    memcpy(p, path, n);
    s_pi[s_pi_n].rom = romOff;
    s_pi[s_pi_n].size = size;
    s_pi[s_pi_n].fileOff = fileOff;
    s_pi[s_pi_n].path = p;
    s_pi_n++;
    /* The folder a caller maps files from is the resources folder;
     * open its manifest so reads no mapped file covers resolve by name */
    if (!gc_res_is_open()) {
        const char* d = strstr(p, "/data/");
        if (d) {
            char dir[1024];
            size_t k = (size_t)(d - p);
            if (k < sizeof dir) { memcpy(dir, p, k); dir[k] = 0; gc_res_open(dir); }
        }
    }
    return 0;
}

void gc_pi_unmap_all(void)
{
    for (int i = 0; i < s_pi_n; i++) free(s_pi[i].path);
    s_pi_n = 0;
}

/* Every cartridge read of the host layer ends here: mapped files,
 * then the resources manifest by name, then — development tools only, when
 * they loaded one — the ROM image (counted, logged ROM-IMAGE). A range none
 * of them serves returns -1 and the caller aborts naming it. */
int gc_pi_read(u32 romOff, void* dst, u32 size)
{
    u8* out = (u8*)dst;
    const u32 rom0 = romOff, size0 = size;
    const char* served = "map";
    while (size) {
        /* (a) registered extracted-file regions (latest registration wins) */
        int hit = -1;
        for (int i = s_pi_n - 1; i >= 0; i--)
            if (romOff >= s_pi[i].rom && romOff - s_pi[i].rom < s_pi[i].size) { hit = i; break; }
        if (hit >= 0) {
            PiRegion* r = &s_pi[hit];
            u32 within = romOff - r->rom;
            u32 n = r->size - within;
            if (n > size) n = size;
            FILE* f = fopen(r->path, "rb");
            if (!f || fseek(f, r->fileOff + within, SEEK_SET) != 0 ||
                fread(out, 1, n, f) != n) {
                if (f) fclose(f);
                fprintf(stderr, "gamecore PI: cannot read %s for ROM 0x%X\n", r->path, romOff);
                return -1;
            }
            fclose(f);
            out += n; romOff += n; size -= n;
            continue;
        }
        /* (b) the resources manifest */
        if (!gc_res_is_open()) { const char* e = getenv("RUSH_RESOURCES"); if (e) gc_res_open(e); }
        if (gc_res_is_open()) {
            int rc = gc_res_cart_read(romOff, out, size);
            if (rc == 0) { served = "manifest"; size = 0; break; }
            if (rc == -3) {
                fprintf(stderr, "gamecore PI: cartridge 0x%06X+0x%X is code (text / ucode of a code image): "
                                "code is not shipped in the resources folder\n", romOff, size);
                gc_cart_log("pi-CODE", romOff, size, 0, "-");
                return -1;
            }
        }
        /* (c) a ROM image a development tool loaded (never the app) */
        const u8* rom = gc_rom_data();
        if (rom && romOff < gc_rom_size()) {
            u32 n = gc_rom_size() - romOff;
            if (n > size) n = size;
            for (int i = 0; i < s_pi_n; i++)
                if (s_pi[i].rom > romOff && s_pi[i].rom - romOff < n) n = s_pi[i].rom - romOff;
            memcpy(out, rom + romOff, n);
            gc_cart_log("ROM-IMAGE", romOff, n, 0, "rom-image");
            served = "rom-image+";
            out += n; romOff += n; size -= n;
            continue;
        }
        fprintf(stderr, "gamecore PI: cartridge 0x%06X+0x%X: no mapped file, no resources-manifest entry%s "
                        "\n", romOff, size, gc_res_is_open() ? "" : " (no resources folder open)");
        gc_cart_log("pi-MISSING", romOff, size, 0, "-");
        return -1;
    }
    {
        const u8* d0 = (const u8*)dst;
        u32 dn = gc_rdram && d0 >= gc_rdram && d0 < gc_rdram + GC_RDRAM_SIZE ? 0x80000000u | (u32)(d0 - gc_rdram) : 0;
        gc_cart_log("pi", rom0, size0, dn, served);
    }
    return 0;
}

int gc_pi_dma_to_rdram(u32 romOff, u32 vAddr, u32 size)
{
    if (gc_mem_ops) {                    /* the native state's address view: read into a buffer, store through it */
        u8* tmp = (u8*)malloc(size ? size : 1);
        int rc = gc_pi_read(romOff, tmp, size);
        if (rc == 0) gc_write(vAddr, tmp, size);
        free(tmp);
        return rc;
    }
    return gc_pi_read(romOff, gc_ptr(vAddr, size), size);
}

s32 osPiStartDma(OSIoMesg* mb, s32 pri, s32 direction, u32 devAddr,
                 void* vAddr, u32 nbytes, OSMesgQueue* mq)
{
    (void)pri;
    if (direction != OS_READ) {
        GC_STUB("osPiStartDma OS_WRITE (cart write) unsupported");
        return -1;
    }
    if (mb) {
        mb->hdr.retQueue = mq;
        mb->dramAddr = vAddr;
        mb->devAddr = devAddr;
        mb->size = nbytes;
    }
    if (gc_pi_read(devAddr & 0x0FFFFFFFu, vAddr, nbytes) != 0)
        gc_fatal("osPiStartDma: ROM 0x%08X+0x%X unresolved", devAddr, nbytes);
    if (mq) osSendMesg(mq, (OSMesg)mb, OS_MESG_NOBLOCK);
    return 0;
}

void osInvalDCache(void* p, s32 len)     { (void)p; (void)len; }
void osInvalICache(void* p, s32 len)     { (void)p; (void)len; }
void osWritebackDCache(void* p, s32 len) { (void)p; (void)len; }
void osWritebackDCacheAll(void)          { }

/* osYieldThread: the host runs each thread body to completion, so a yield returns at once (native/nat_platform.c has the scheduler's version;
 * audio/musyx/hw_dma_wait.c and hw_task_wait.c call this symbol directly) */
void osYieldThread(void)                 { }

u32 osVirtualToPhysical(void* p)
{
    gc_rdram_init();
    u8* b = (u8*)p;
    if (b < gc_rdram || b >= gc_rdram + GC_RDRAM_SIZE)
        gc_fatal("osVirtualToPhysical: host pointer %p not in RDRAM mirror", p);
    return (u32)(b - gc_rdram);
}

void* osPhysicalToVirtual(u32 addr) { return gc_ptr(addr, 1); }
