/*
 * os_kernel.h -- the libultra kernel routines of the native build, typed over the platform objects of native/nat_platform.h.
 *
 * The routines of the ROM's kernel (thread queues and dispatcher, exception handler, interrupt delivery, the SP / DP / SI / AI /
 * PI / VI device access, the TLB and the CP0 registers, the PI device timing) as C functions on typed objects:
 *
 *   thread       KThread has nat_platform's OSThread as its first member (next, priority, state, flags, id) and adds what the
 *                kernel keeps (the queue the thread is linked into, the FPU flag, the saved KContext). Queues (the run queue,
 *                the blocked-thread lists of an OSMesgQueue) are OSThread pointers ended by NULL, ordered by priority with equal
 *                priorities in arrival order; the ROM ends them with a sentinel of priority -1, and the walk is the same for
 *                every priority >= 0.
 *   CPU          KCpu is what an exception sees of the processor: the registers of the interrupted code and the CP0 words
 *                Status, Cause, EPC and BadVAddr; __osDispatchThread loads a thread's KContext into it. KContext is the
 *                libultra context (register order and members).
 *   hardware     NatHwReg words of the RCP and PI registers (os_hw.c): a read returns the last value the code or the host wrote;
 *                the address registers (SP / PI DRAM address, VI origin) hold host pointers, osVirtualToPhysical does not exist.
 *                Devices never become busy on their own: the host acts on a write through nat_hw_set_write_hook.
 *
 * Names are the libultra names of the routines; where the ROM table (tools/coverage/data/functions.csv) names the address
 * differently the definition's comment has `ROM: address table-name`.
 */
#ifndef OS_KERNEL_H
#define OS_KERNEL_H

#include <stddef.h>
#include <stdint.h>
#include "native/nat_platform.h"

/* ---- CPU and thread context */
typedef struct KContext {
    uint64_t at, v0, v1, a0, a1, a2, a3;
    uint64_t t0, t1, t2, t3, t4, t5, t6, t7;
    uint64_t s0, s1, s2, s3, s4, s5, s6, s7;
    uint64_t t8, t9, gp, sp, s8, ra;
    uint64_t lo, hi;
    uint32_t sr, pc, cause, badvaddr, rcp, fpcsr;
    uint64_t fpr[16];                   /* $f0, $f2 ... $f30 */
} KContext;

typedef struct KThread {
    OSThread os;                        /* next, priority, state, flags, id: the platform's record */
    OSThread **queue;                   /* the queue the thread is linked into (set by __osEnqueueThread) */
    uint32_t fp;                        /* nonzero: the thread uses the FPU and its context saves it */
    KContext ctx;
} KThread;

#define K_SR_EXL 0x2u
#define K_SR_IM 0xFF00u
#define K_SR_CU1 0x20000000u

typedef struct KCpu {
    KContext r;                         /* registers of the interrupted code (sr, pc, cause, badvaddr, rcp, fpcsr unused) */
    uint32_t status, cause, epc, badvaddr, compare, count, fpcsr;
} KCpu;

/* ---- kernel state */
extern OSThread *os_run_queue;          /* runnable threads by priority */
extern KThread *__osRunningThread;
extern KThread *__osFaultedThread;
extern uint32_t __osGlobalIntMask;      /* SR interrupt-mask bits 8..15 and RCP mask bits 16..21 the kernel keeps enabled */
extern uint32_t __osShutdown;

typedef struct KEventState { OSMesgQueue *mq; OSMesg msg; } KEventState;
extern KEventState __osEventStateTab[OS_NUM_EVENTS];

typedef int32_t (*KHwIntHandler)(uint32_t arg);
typedef struct KHwIntSlot { KHwIntHandler handler; void *stack; } KHwIntSlot;
extern KHwIntSlot __osHwIntTable[2];    /* [1]: the cartridge interrupt */
extern KHwIntSlot __osPiIntHandler;

extern const uint16_t __osRcpImTable[64];   /* the MI_INTR_MASK write for a 6-bit RCP interrupt mask */

/* ---- hardware registers */
typedef enum NatHwReg {
    HW_SP_MEM_ADDR, HW_SP_DRAM_ADDR, HW_SP_RD_LEN, HW_SP_WR_LEN, HW_SP_STATUS, HW_SP_PC,
    HW_DPC_STATUS,
    HW_MI_MODE, HW_MI_INTR, HW_MI_INTR_MASK,
    HW_VI_STATUS, HW_VI_ORIGIN, HW_VI_WIDTH, HW_VI_INTR, HW_VI_CURRENT, HW_VI_BURST, HW_VI_V_SYNC, HW_VI_H_SYNC, HW_VI_LEAP,
    HW_VI_H_START, HW_VI_V_START, HW_VI_V_BURST, HW_VI_X_SCALE, HW_VI_Y_SCALE,
    HW_AI_STATUS,
    HW_SI_STATUS,
    HW_PI_DRAM_ADDR, HW_PI_CART_ADDR, HW_PI_RD_LEN, HW_PI_WR_LEN, HW_PI_STATUS,
    HW_PI_DOM1_LAT, HW_PI_DOM1_PWD, HW_PI_DOM1_PGS, HW_PI_DOM1_RLS,
    HW_PI_DOM2_LAT, HW_PI_DOM2_PWD, HW_PI_DOM2_PGS, HW_PI_DOM2_RLS,
    HW_COUNT
} NatHwReg;

uint32_t nat_hw_read(NatHwReg reg);
void nat_hw_write(NatHwReg reg, uint32_t value);
const void *nat_hw_read_ptr(NatHwReg reg);              /* HW_SP_DRAM_ADDR, HW_PI_DRAM_ADDR, HW_VI_ORIGIN */
void nat_hw_write_ptr(NatHwReg reg, const void *p);
typedef void (*NatHwWriteHook)(NatHwReg reg, uint32_t value, void *ud);
void nat_hw_set_write_hook(NatHwWriteHook fn, void *ud);   /* the host side of the devices, called after every write */

/* the cartridge bus: osPiRawReadIo, osPiWriteWord and osEPiRaw*Io access the word at a device address; the host supplies it */
typedef struct NatCartBus {
    uint32_t (*read32)(uint32_t dev_addr, void *ud);
    void (*write32)(uint32_t dev_addr, uint32_t value, void *ud);
    void *ud;
} NatCartBus;
void nat_cart_set_bus(const NatCartBus *bus);           /* NULL: reads give 0, writes vanish */
uint32_t nat_cart_read32(uint32_t dev_addr);
void nat_cart_write32(uint32_t dev_addr, uint32_t value);
extern uint32_t osRomBase;              /* the base the PI DMA device offsets are added to */

/* CP0 and the TLB as host state (32 entries; the kernel flushes, wires and probes it) */
typedef struct KTlbEntry { uint32_t entry_hi, entry_lo0, entry_lo1, page_mask; } KTlbEntry;
typedef struct KCp0 {
    uint32_t status, cause, count, compare, index, entry_hi, entry_lo0, entry_lo1, page_mask, wired;
    KTlbEntry tlb[32];
    uint32_t fpcsr;
} KCp0;
extern KCp0 k_cp0;

/* ---- thread queues and the dispatcher */
void __osEnqueueThread(OSThread **queue, KThread *t);
KThread *__osPopThread(OSThread **queue);
void __osDequeueThread(OSThread **queue, OSThread *t);
void __osDispatchThread(KCpu *cpu);
void __osCleanupThread(KCpu *cpu, OSThread **queue);
void __osExceptionPanic(void);
int32_t osGetThreadPriority(KThread *t);                /* NULL: the running thread */

/* ---- exceptions and interrupt delivery */
void __osException(KCpu *cpu);
void __osExceptionPreamble(KCpu *cpu);
void __osSendInterrupt(uint32_t event_offset);          /* the event index * 8 */

/* ---- SP, DP, SI, AI */
void __osSpSetStatus(uint32_t value);
int32_t __osSpSetPc(uint32_t pc);
int32_t __osSpDma(int32_t direction, uint32_t sp_addr, void *dram, uint32_t length);
int32_t __osSpDeviceBusy(void);
int32_t osDpIsBusy(void);
int32_t __osAiDeviceBusy(void);
int32_t __osSiDeviceBusy(void);

/* ---- PI */
/* the transfer record of a 64DD-type handle (type 2): the block-transfer commands the device manager runs */
typedef struct KLeoBlock {
    int32_t status;                                     /* 0x1D: waiting for the drive; the manager sets 4 when it ran the command */
    int32_t remaining_before;                           /* the word the manager reduces by `consumed` before a command */
    int32_t reserved;
    int32_t consumed;
    int32_t pad[2];
} KLeoBlock;
typedef struct KLeoTransfer {
    uint32_t cmd_type;                                  /* 0 or 1: served by the block loop, else by the message type */
    uint16_t state;                                     /* 2: read command */
    uint16_t block_num;
    int32_t err_status;                                 /* -1 until the command completes */
    uint32_t reserved;
    uint32_t bm_ctl_shadow;                             /* the value the buffer-manager control register gets */
    KLeoBlock block[2];
} KLeoTransfer;

typedef struct KPiHandle {
    struct KPiHandle *next;
    uint8_t type, latency, page_size, rel_duration, pulse, domain;
    uint32_t base_address;
    KLeoTransfer transfer;
} KPiHandle;
extern KPiHandle *__osPiDevList[2];                     /* the timing record last programmed into each domain */
extern KPiHandle k_pi_default[2];                       /* the power-on timing of each domain (__osPiReadDeviceType) */

typedef struct KPiMgr {
    int32_t active;                                     /* nonzero once the PI manager exists */
    OSMesgQueue *cmd_queue;
} KPiMgr;
extern KPiMgr __osPiMgr;
extern int32_t __osPiInitialized;

void __osPiReadDeviceType(void);
int32_t osPiRawReadIo(uint32_t dev_addr, uint32_t *data);
int32_t osPiWriteWord(uint32_t dev_addr, uint32_t data);
int32_t osPiReadWord(uint32_t dev_addr, uint32_t *data);
int32_t __osPiRawStartDma(int32_t direction, uint32_t dev_addr, void *dram, uint32_t size);
int32_t osPiSetDeviceTiming(KPiHandle *handle, int32_t direction, uint32_t dev_addr, void *dram, uint32_t size);
int32_t __osEPiRawWriteIo(KPiHandle *handle, uint32_t dev_addr, uint32_t data);
int32_t __osEPiRawReadIo(KPiHandle *handle, uint32_t dev_addr, uint32_t *data);
OSMesgQueue *osPiGetCmdQueue(void);
void osPiInit(void);
void osPiGetAccess(void);
void osPiReleaseAccess(void);

/* the device manager: osSpTaskLoad_full is its thread body, serving the commands of the cmd queue */
typedef struct KIoMsg {
    uint16_t type;                                      /* 10 loopback, 11 / 12 DMA read / write, 15 / 16 handle DMA read / write */
    uint8_t pri, status;
    OSMesgQueue *ret_queue;
    void *dram_addr;
    uint32_t dev_addr;
    uint32_t size;
    KPiHandle *pi_handle;
} KIoMsg;
typedef struct KDevMgr {
    int32_t active;
    OSThread *thread;
    OSMesgQueue *cmd_queue;
    OSMesgQueue *evt_queue;
    OSMesgQueue *acs_queue;
    int32_t (*dma_handler)(int32_t direction, uint32_t dev_addr, void *dram, uint32_t size);
    int32_t (*edma_handler)(KPiHandle *handle, int32_t direction, uint32_t dev_addr, void *dram, uint32_t size);
} KDevMgr;
void osSpTaskLoad_full(KDevMgr *mgr);

/* ---- CPU registers, TLB, interrupt mask */
void __osSetSR(uint32_t value);
uint32_t __osGetSR(void);
uint32_t __osSetFpcCsr(uint32_t value);                 /* returns the old value */
uint32_t osCauseGet(void);
void __osTlbFlush(void);
void __osTlbInit(void);
int32_t __osProbeTLB(uint32_t vaddr);                   /* the physical address the TLB maps vaddr to, or -1 */
void __osSetGlobalIntMask(uint32_t mask);
void __osResetGlobalIntMask(uint32_t mask);

/* ---- timers and the video interface */
typedef struct KTimerList {
    struct KTimerList *next, *prev;
    uint64_t interval, remaining;
    OSMesgQueue *mq;
    OSMesg msg;
} KTimerList;
extern KTimerList k_timer_head;
extern uint64_t k_vi_time_accum;
extern uint32_t k_vi_last_count, k_vi_retrace_count;
void __osTimerServicesInit(void);

typedef struct KViFieldRegs { uint32_t origin, y_scale, v_start, v_burst, v_intr; } KViFieldRegs;
typedef struct KViMode {
    uint8_t type;
    uint32_t ctrl, width, burst, v_sync, h_sync, leap, h_start, x_scale, v_current;
    KViFieldRegs field[2];
} KViMode;
typedef struct KViContext {
    uint16_t state;     /* 2: x scale is relative, 4: y scale is relative, 0x10: new frame buffer, 0x20: black, 0x40 / 0x80: special features */
    uint16_t retrace_count;
    const void *framep;                                 /* the frame buffer */
    KViMode *modep;
    uint32_t control;
    OSMesgQueue *mq;
    OSMesg msg;
    uint32_t x_scale;
    float y_factor;
    uint16_t special_origin;
    uint32_t y_scale;
} KViContext;
extern KViContext *__osViCurr;
extern KViContext *__osViNext;
extern KViContext k_vi_contexts[2];
extern KViMode k_vi_mode_table[3];                      /* PAL, MPAL, NTSC (osTvType 0, 2, other) */
extern uint32_t osTvType;
extern uint32_t k_vi_mgr_event_count;

typedef struct KViModeRec {                             /* the 64-byte mode record osViModeTableGet copies */
    uint32_t word_before[4];
    const void *phys[7];                                /* the seven address words (physical in the ROM, pointers here) */
    uint32_t word_after[8];
} KViModeRec;
const KViModeRec *osViModeTableGet(const KViModeRec *src);
KViContext *osViGetCurrentContext(void);
void osViInit(void);
void __osViSwapContext(void);

#endif
