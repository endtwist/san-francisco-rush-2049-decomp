/*
 * boot_libultra — libultra controller (SI) and timer code of the ROM.
 *
 * Hand ports of the controller and timer functions: the SI access queue, the controller request and read packing
 * (__osPackRequestData, __osPackReadData), osContInit, osContStartQuery / osContGetQuery, osContStartReadData / osContGetReadData,
 * and the timer list (__osSetTimerIntr, __osInsertTimer, osSetTimer, __osTimerInterrupt).
 *
 * Native: the code works on typed objects. The controller packets are a 64-byte PIF block (s_pif, the __osContPifRam of the ROM, sent
 * to the PIF by kport_si_dma), the answers are OSContStatus / OSContPad records, the timers an OSTimer list with a sentinel
 * node (s_timers), the message queues OSMesgQueue pointers. The controller state words (__osContLastCmd, __osMaxControllers,
 * __osContinitialized, __osSiInitialized, __osTimerCounter) are the native globals lastcmd, maxcont, __osContPifBuf, __osSiInitialized and
 * timercnt. Everything the code asks of the kernel and the hardware (the SI access queue, the PIF DMA and its completion queue, the clock,
 * COMPARE, the power-on wait) goes through the kernel port of boot_pfs.h (kport_*, boot_pfs_rom.c): the only place that still names an
 * emulated-kernel object by address. Interrupts are not disabled around the timer list: the kernel runs one thread at a time and an event is
 * delivered only when a thread waits.
 * The ROM-address entries at the end are the registry entries of the functions the emulated runtime calls by address (osContInit,
 * osContStartQuery, osContGetQuery, osContStartReadData, osContGetReadData, __osTimerInterrupt, the SI access functions); they read the
 * N64 records the callers pass into typed objects and write back what the call changed. The packing, the status parsing and the timer
 * list functions are called directly and have no entry.
 *
 * ROM: 0x8000E560  __osSiCreateAccessQueue
 * ROM: 0x8000E5B0  __osSiGetAccess
 * ROM: 0x8000E5F4  __osSiRelAccess
 * ROM: 0x80009658  __osPackRequestData
 * ROM: 0x800098E0  __osPackReadData
 * ROM: 0x800095AC  __osContGetInitData
 * ROM: 0x80009450  osContInit
 * ROM: 0x80009730  osContStartQuery
 * ROM: 0x800097AC  osContGetQuery
 * ROM: 0x800097D0  osContStartReadData
 * ROM: 0x80009854  osContGetReadData
 * ROM: 0x8000C294  __osSetTimerIntr
 * ROM: 0x8000C308  __osInsertTimer
 * ROM: 0x8000E3D0  osSetTimer
 * ROM: 0x8000C11C  __osTimerInterrupt
 */
#include "boot.h"
#include "native/types.h"
#include "boot_libultra.h"

#define CONT_POWER_ON_COUNTS 0x0165A0BCull      /* 500 ms of 46.875 MHz counts */
#define PIF_CONTROL_OFFSET 0x3C                 /* the control word of the PIF block */
#define CONT_BLOCK_BYTES 8                      /* one controller's command / answer block */

/* ---- state ---------------------------------------------------------------------- */
static uint8_t s_pif[64];                       /* __osContPifRam */
static OSTimer s_timers = { &s_timers, &s_timers };     /* __osTimerList: the sentinel of the circular list */

uint8_t pfs_port_last_cmd(void) { return lastcmd; }
void pfs_port_set_last_cmd(uint8_t cmd) { lastcmd = cmd; }

/* ---- SI access ------------------------------------------------------------------ */
/* __osSiCreateAccessQueue 0x8000E560 */
void bl_si_create_access(void)
{
    __osSiInitialized = 1;
    kport_si_queue_create();
}
/* __osSiGetAccess 0x8000E5B0 */
void bl_si_get_access(void)
{
    if (__osSiInitialized == 0) bl_si_create_access();
    kport_si_queue_take();
}
/* __osSiRelAccess 0x8000E5F4 */
void bl_si_rel_access(void)
{
    kport_si_queue_give();
}

/* ---- controller packets --------------------------------------------------------- */
/* the control word of the block, then one block of `command` bytes per controller and the end marker */
static void pif_pack(const uint8_t block[CONT_BLOCK_BYTES])
{
    memset(s_pif, 0, PIF_CONTROL_OFFSET);
    s_pif[PIF_CONTROL_OFFSET + 3] = 1;
    uint8_t *p = s_pif;
    for (int32_t i = 0; i < (int32_t)maxcont; i++, p += CONT_BLOCK_BYTES)
        memcpy(p, block, CONT_BLOCK_BYTES);
    *p = 0xFE;
}

/* __osPackRequestData 0x80009658 (cmd): zero PIF RAM words 0..14, control word = 1, per controller {FF 01 03 cmd FF FF FF FF}, then FE */
void bl_pack_request(uint32_t cmd)
{
    const uint8_t block[CONT_BLOCK_BYTES] = { 0xFF, 1, 3, (uint8_t)cmd, 0xFF, 0xFF, 0xFF, 0xFF };
    pif_pack(block);
}
/* __osPackReadData 0x800098E0: {FF 01 04 01 FF FF FF FF} per controller */
void bl_pack_read(void)
{
    const uint8_t block[CONT_BLOCK_BYTES] = { 0xFF, 1, 4, 1, 0xFF, 0xFF, 0xFF, 0xFF };
    pif_pack(block);
}

/* __osContGetInitData 0x800095AC (u8 *bitpattern, OSContStatus *status) */
void bl_cont_get_init(uint8_t *bitpattern, OSContStatus *status)
{
    uint32_t bits = 0;
    const uint8_t *block = s_pif;

    for (int32_t i = 0; i < (int32_t)maxcont; i++, block += CONT_BLOCK_BYTES, status++) {
        uint8_t rx = block[2];
        uint8_t err = (uint8_t)((rx & 0xC0) >> 4);

        status->errnum = err;
        if (err == 0) {
            status->type = (uint16_t)(block[5] << 8 | block[4]);
            bits = (bits | (1u << i)) & 0xFF;
            status->status = block[6];
        }
    }
    *bitpattern = (uint8_t)bits;
}

/* osContInit 0x80009450 (mq, *bitpattern, *status) */
int32_t osContInit(OSMesgQueue *mq, uint8_t *bitpattern, OSContStatus *status)
{
    int32_t ret;
    uint64_t now;

    if (__osContPifBuf != 0) return 0;
    __osContPifBuf = 1;
    now = kport_get_time();
    if (now < CONT_POWER_ON_COUNTS) kport_power_on_wait(CONT_POWER_ON_COUNTS - now);
    maxcont = 4;
    bl_pack_request(0);
    kport_si_dma(1, s_pif);
    kport_wait_si(mq);
    ret = kport_si_dma(0, s_pif);
    kport_wait_si(mq);
    bl_cont_get_init(bitpattern, status);
    lastcmd = 0;
    bl_si_create_access();
    kport_eeprom_queue_create();
    return ret;
}

/* osContStartQuery 0x80009730 (mq) */
int32_t osContStartQuery(OSMesgQueue *mq)
{
    int32_t ret;

    bl_si_get_access();
    if (lastcmd != 0) {
        bl_pack_request(0);
        kport_si_dma(1, s_pif);
        kport_wait_si(mq);
    }
    ret = kport_si_dma(0, s_pif);
    lastcmd = 0;
    bl_si_rel_access();
    return ret;
}
/* osContGetQuery 0x800097AC (status): the bitpattern goes to a dead local */
void osContGetQuery(OSContStatus *status)
{
    uint8_t unused;

    bl_cont_get_init(&unused, status);
}
/* osContStartReadData 0x800097D0 (mq) */
int32_t osContStartReadData(OSMesgQueue *mq)
{
    int32_t ret;

    bl_si_get_access();
    if (lastcmd != 1) {
        bl_pack_read();
        kport_si_dma(1, s_pif);
        kport_wait_si(mq);
    }
    ret = kport_si_dma(0, s_pif);
    lastcmd = 1;
    bl_si_rel_access();
    return ret;
}
/* osContGetReadData 0x80009854 (OSContPad *pad): {u16 button; s8 x, y; u8 errno} per controller */
void osContGetReadData(OSContPad *pad)
{
    const uint8_t *block = s_pif;

    for (int32_t i = 0; i < (int32_t)maxcont; i++, block += CONT_BLOCK_BYTES, pad++) {
        uint8_t err = (uint8_t)((block[2] & 0xC0) >> 4);

        pad->errnum = err;
        if (err == 0) {
            pad->button = (uint16_t)(block[4] << 8 | block[5]);
            pad->stick_x = (int8_t)block[6];
            pad->stick_y = (int8_t)block[7];
        }
    }
}

/* ---- timers --------------------------------------------------------------------- */
/* __osSetTimerIntr 0x8000C294 (u64 value): COMPARE = COUNT + value, the count the interval is measured from is kept */
void bl_set_timer_intr(uint64_t value)
{
    uint64_t compare;

    timercnt = kport_count();
    compare = timercnt + value;
    kport_set_compare((uint32_t)compare);
}

/* __osInsertTimer 0x8000C308 (t): the timer goes into the list in order of its value; the value becomes relative to its predecessor and
 * the successor's is reduced by it. Returns the relative value. */
uint64_t bl_insert_timer(OSTimer *t)
{
    OSTimer *it = s_timers.next;
    uint64_t value = t->value;

    while (it != &s_timers && value > it->value) {
        value -= it->value;
        it = it->next;
    }
    t->value = value;
    if (it != &s_timers) it->value -= value;
    t->next = it;
    t->prev = it->prev;
    it->prev->next = t;
    it->prev = t;
    return value;
}

/* osSetTimer 0x8000E3D0 (t, countdown, interval, mq, msg) */
int32_t bl_set_timer(OSTimer *t, uint64_t countdown, uint64_t interval, OSMesgQueue *mq, uint32_t msg)
{
    uint64_t value;

    t->next = NULL;
    t->prev = NULL;
    t->interval = interval;
    t->value = countdown != 0 ? countdown : interval;
    t->mq = mq;
    t->msg = msg;
    value = bl_insert_timer(t);
    if (s_timers.next == t) bl_set_timer_intr(value);
    return 0;
}

/* __osTimerServicesInit: the list is empty (the sentinel points at itself) */
void bl_timers_reset(void)
{
    s_timers.next = &s_timers;
    s_timers.prev = &s_timers;
    s_timers.interval = 0;
    s_timers.value = 0;
    s_timers.mq = NULL;
    s_timers.msg = 0;
}

/* __osTimerInterrupt 0x8000C11C (viMgrMain, COUNTER message): the first timer is due or COMPARE is set for what is left of it */
void bl_timer_interrupt(void)
{
    if (s_timers.next == &s_timers) return;
    for (;;) {
        OSTimer *t = s_timers.next;
        uint32_t count;
        uint32_t elapsed;

        if (t == &s_timers) {
            kport_set_compare(0);
            timercnt = 0;
            return;
        }
        count = kport_count();
        elapsed = count - timercnt;
        timercnt = count;
        if (elapsed < t->value) {
            t->value -= elapsed;
            bl_set_timer_intr(t->value);
            return;
        }
        t->prev->next = t->next;
        t->next->prev = t->prev;
        t->next = NULL;
        t->prev = NULL;
        if (t->mq != NULL) kport_send_mesg(t->mq, t->msg);
        if (t->interval != 0) {
            t->value = t->interval;
            bl_insert_timer(t);
        }
    }
}

/* ---- the registry entries (the N64 records the emulated callers pass) ---------------- */
#include "rom_calls.h"
/* the typed functions above have the names of registry macros: the entries below call them */

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define I(k) (a[k].v.i)

/* OSContStatus ×4 at an address: type +0 (u16), status +2, errnum +3 */
static void status_load(uint32_t addr, OSContStatus st[MAXCONTROLLERS])
{
    for (int i = 0; i < MAXCONTROLLERS; i++, addr += 4) {
        st[i].type = pp_ld_u16(addr);
        st[i].status = pp_ld_u8(addr + 2);
        st[i].errnum = pp_ld_u8(addr + 3);
    }
}
static void status_store(uint32_t addr, const OSContStatus was[MAXCONTROLLERS], const OSContStatus now[MAXCONTROLLERS])
{
    for (int i = 0; i < MAXCONTROLLERS; i++, addr += 4) {
        if (now[i].type != was[i].type) pp_st_u16(addr, now[i].type);
        if (now[i].status != was[i].status) pp_st_u8(addr + 2, now[i].status);
        if (now[i].errnum != was[i].errnum) pp_st_u8(addr + 3, now[i].errnum);
    }
}

static PPRet t_si_create(const PPArg *a) { RET0; (void)a; bl_si_create_access(); return r; }
static PPRet t_si_get(const PPArg *a)    { RET0; (void)a; bl_si_get_access(); return r; }
static PPRet t_si_rel(const PPArg *a)    { RET0; (void)a; bl_si_rel_access(); return r; }
static PPRet t_cont_init(const PPArg *a)
{
    RET0;
    OSContStatus was[MAXCONTROLLERS], now[MAXCONTROLLERS];
    uint8_t bits = pp_ld_u8(I(1));

    status_load(I(2), was);
    memcpy(now, was, sizeof now);
    r.i = (u32)osContInit(kport_queue_of(I(0)), &bits, now);
    status_store(I(2), was, now);
    pp_st_u8(I(1), bits);
    return r;
}
static PPRet t_start_q(const PPArg *a)   { RET0; r.i = (u32)osContStartQuery(kport_queue_of(I(0))); return r; }
static PPRet t_get_q(const PPArg *a)
{
    RET0;
    OSContStatus was[MAXCONTROLLERS], now[MAXCONTROLLERS];

    status_load(I(0), was);
    memcpy(now, was, sizeof now);
    osContGetQuery(now);
    status_store(I(0), was, now);
    return r;
}
static PPRet t_start_rd(const PPArg *a)  { RET0; r.i = (u32)osContStartReadData(kport_queue_of(I(0))); return r; }
/* OSContPad ×4 at an address (6 bytes each): button +0 (u16), stick_x +2, stick_y +3, errnum +4 */
static PPRet t_get_rd(const PPArg *a)
{
    RET0;
    OSContPad was[MAXCONTROLLERS], now[MAXCONTROLLERS];
    uint32_t addr = I(0);

    for (int i = 0; i < MAXCONTROLLERS; i++, addr += 6) {
        was[i].button = pp_ld_u16(addr);
        was[i].stick_x = pp_ld_s8(addr + 2);
        was[i].stick_y = pp_ld_s8(addr + 3);
        was[i].errnum = pp_ld_u8(addr + 4);
    }
    memcpy(now, was, sizeof now);
    osContGetReadData(now);
    addr = I(0);
    for (int i = 0; i < MAXCONTROLLERS; i++, addr += 6) {
        if (now[i].button != was[i].button) pp_st_u16(addr, now[i].button);
        if (now[i].stick_x != was[i].stick_x) pp_st_s8(addr + 2, now[i].stick_x);
        if (now[i].stick_y != was[i].stick_y) pp_st_s8(addr + 3, now[i].stick_y);
        if (now[i].errnum != was[i].errnum) pp_st_u8(addr + 4, now[i].errnum);
    }
    return r;
}
static PPRet t_timer_int(const PPArg *a) { RET0; (void)a; bl_timer_interrupt(); return r; }

#define E(nm, ad, sg, rt, fn) static const PPPortInfo bl_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(__osSiCreateAccessQueue, 0x8000E560u, "",         'v', t_si_create)
E(__osSiGetAccess,         0x8000E5B0u, "",         'v', t_si_get)
E(__osSiRelAccess,         0x8000E5F4u, "",         'v', t_si_rel)
E(osContInit,              0x80009450u, "iii",      'i', t_cont_init)
E(osContStartQuery,        0x80009730u, "i",        'i', t_start_q)
E(osContGetQuery,          0x800097ACu, "i",        'v', t_get_q)
E(osContStartReadData,     0x800097D0u, "i",        'i', t_start_rd)
E(osContGetReadData,       0x80009854u, "i",        'v', t_get_rd)
E(__osTimerInterrupt,      0x8000C11Cu, "",         'v', t_timer_int)
#undef E

const PPPortInfo *const boot_libultra_entries[] = {
    &bl___osSiCreateAccessQueue, &bl___osSiGetAccess, &bl___osSiRelAccess, &bl_osContInit, &bl_osContStartQuery,
    &bl_osContGetQuery, &bl_osContStartReadData, &bl_osContGetReadData, &bl___osTimerInterrupt, NULL
};
