/*
 * os_hw.c -- the hardware and kernel state of the libultra routines (os_kernel.h): the RCP / PI register words, the cartridge bus,
 * the CP0 and TLB host state, the kernel globals and the RCP interrupt-mask table.
 *
 * ROM: data of the kernel (__osGlobalIntMask, __osRcpImTable, __osEventStateTab, __osHwIntTable, __osPiIntHandler, __osShutdown,
 *      __osRunningThread, __osFaultedThread: the words the routines of os_thread.c, os_exception.c, os_dev.c and os_cpu.c read).
 * Native: typed objects; the register file is an array of words indexed by NatHwReg, the pointer registers are a second array.
 */
#include "libultra/os_kernel.h"

#include <string.h>

OSThread *os_run_queue;
KThread *__osRunningThread;
KThread *__osFaultedThread;
uint32_t __osGlobalIntMask = 0x003FFF01u;       /* every RCP interrupt and the kernel's CPU interrupts enabled at start */
uint32_t __osShutdown;
KEventState __osEventStateTab[OS_NUM_EVENTS];
KHwIntSlot __osHwIntTable[2];
KHwIntSlot __osPiIntHandler;
uint32_t osRomBase = 0xB0000000u;
uint32_t osTvType = 1;                          /* 0 PAL, 1 NTSC, 2 MPAL */
KCp0 k_cp0;

/* MI_INTR_MASK write for the RCP interrupt mask m: bit i of m set writes "set mask i" (bit 2i+1), clear writes "clear mask i" (bit 2i) */
#define IM_BIT(m, i) ((((m) >> (i)) & 1) ? (2u << (2 * (i))) : (1u << (2 * (i))))
#define IM(m) ((uint16_t)(IM_BIT(m, 0) | IM_BIT(m, 1) | IM_BIT(m, 2) | IM_BIT(m, 3) | IM_BIT(m, 4) | IM_BIT(m, 5)))
const uint16_t __osRcpImTable[64] = {
    IM(0), IM(1), IM(2), IM(3), IM(4), IM(5), IM(6), IM(7),
    IM(8), IM(9), IM(10), IM(11), IM(12), IM(13), IM(14), IM(15),
    IM(16), IM(17), IM(18), IM(19), IM(20), IM(21), IM(22), IM(23),
    IM(24), IM(25), IM(26), IM(27), IM(28), IM(29), IM(30), IM(31),
    IM(32), IM(33), IM(34), IM(35), IM(36), IM(37), IM(38), IM(39),
    IM(40), IM(41), IM(42), IM(43), IM(44), IM(45), IM(46), IM(47),
    IM(48), IM(49), IM(50), IM(51), IM(52), IM(53), IM(54), IM(55),
    IM(56), IM(57), IM(58), IM(59), IM(60), IM(61), IM(62), IM(63),
};

static uint32_t g_reg[HW_COUNT];
static const void *g_ptr[HW_COUNT];
static NatHwWriteHook g_hook;
static void *g_hook_ud;
static NatCartBus g_bus;

uint32_t nat_hw_read(NatHwReg reg)
{
    return g_reg[reg];
}

void nat_hw_write(NatHwReg reg, uint32_t value)
{
    g_reg[reg] = value;
    if (g_hook)
        g_hook(reg, value, g_hook_ud);
}

const void *nat_hw_read_ptr(NatHwReg reg)
{
    return g_ptr[reg];
}

void nat_hw_write_ptr(NatHwReg reg, const void *p)
{
    g_ptr[reg] = p;
    if (g_hook)
        g_hook(reg, 0, g_hook_ud);
}

void nat_hw_set_write_hook(NatHwWriteHook fn, void *ud)
{
    g_hook = fn;
    g_hook_ud = ud;
}

void nat_cart_set_bus(const NatCartBus *bus)
{
    if (bus)
        g_bus = *bus;
    else
        memset(&g_bus, 0, sizeof g_bus);
}

uint32_t nat_cart_read32(uint32_t dev_addr)
{
    return g_bus.read32 ? g_bus.read32(dev_addr, g_bus.ud) : 0;
}

void nat_cart_write32(uint32_t dev_addr, uint32_t value)
{
    if (g_bus.write32)
        g_bus.write32(dev_addr, value, g_bus.ud);
}
