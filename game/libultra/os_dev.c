/*
 * os_dev.c -- device access of the kernel (libultra): SP, DP, SI, AI status and DMA, the PI (cartridge bus, DMA, device timing,
 * access lock) and the device manager's task loop, on the register words and the cartridge bus of os_kernel.h.
 *
 * ROM: 0x8000D640 __osSpSetStatus
 * ROM: 0x8000D650 __osSpSetPc
 * ROM: 0x8000D680 __osSpDma
 * ROM: 0x8000D710 __osSpDeviceBusy
 * ROM: 0x8000D740 osDpIsBusy
 * ROM: 0x8000FB60 __osAiDeviceBusy
 * ROM: 0x8000FD70 __osSiDeviceBusy
 * ROM: 0x8000D7A0 osPiRawReadIo
 * ROM: 0x8000D7F0 osPiWriteWord
 * ROM: 0x8000DC80 osPiReadWord
 * ROM: 0x8000DCD0 __osPiRawStartDma
 * ROM: 0x8000DDA0 osPiSetDeviceTiming (the body is osEPiRawStartDma: sets the domain timing, starts the DMA)
 * ROM: 0x8000FE00 __osEPiRawWriteIo
 * ROM: 0x8000FF60 __osEPiRawReadIo
 * ROM: 0x8000E390 osPiGetCmdQueue
 * ROM: 0x8000DBC0 osPiInit
 * ROM: 0x8000DC10 osPiGetAccess
 * ROM: 0x8000DC54 osPiReleaseAccess
 * ROM: 0x80008128 __osPiReadDeviceType
 * ROM: 0x8000DF80 osSpTaskLoad_full (the device manager's thread body, __osDevMgrMain)
 *
 * Native: a DMA address is a host pointer in the pointer registers; the cartridge word of a device address comes from the host's
 * NatCartBus. A busy device is a nonzero status the host writes (nat_hw_write_hook); the busy tests read the same words the ROM does.
 */
#include "libultra/os_kernel.h"

#include <string.h>

#define SP_STATUS_BUSY_BITS 0x1Cu       /* DMA busy, DMA full, I/O busy */
#define SP_STATUS_HALT 0x01u
#define DPC_STATUS_DMA_BUSY 0x100u
#define AI_STATUS_FULL 0x80000000u
#define SI_STATUS_BUSY_BITS 0x03u
#define PI_STATUS_BUSY_BITS 0x03u
#define PI_STATUS_CLEAR_INTR 2u
#define CART_ADDRESS_MASK 0x1FFFFFFFu

#define OS_READ 0
#define OS_WRITE 1
#define DEVICE_TYPE_LEO 2
#define MESG_TYPE_LOOPBACK 10
#define MESG_TYPE_DMAREAD 11
#define MESG_TYPE_DMAWRITE 12
#define MESG_TYPE_EDMAREAD 15
#define MESG_TYPE_EDMAWRITE 16

KPiHandle k_pi_default[2];
KPiHandle *__osPiDevList[2] = { &k_pi_default[0], &k_pi_default[1] };
KPiMgr __osPiMgr;
int32_t __osPiInitialized;
static OSMesgQueue g_pi_access_queue;
static OSMesg g_pi_access_msg;

/* ---------------------------------------------------------------------------------------------------- SP, DP, SI, AI */
void __osSpSetStatus(uint32_t value)
{
    nat_hw_write(HW_SP_STATUS, value);
}

/* Sets the SP program counter; only while the SP is halted, else -1. */
int32_t __osSpSetPc(uint32_t pc)
{
    if ((nat_hw_read(HW_SP_STATUS) & SP_STATUS_HALT) == 0)
        return -1;
    nat_hw_write(HW_SP_PC, pc);
    return 0;
}

int32_t __osSpDeviceBusy(void)
{
    return (nat_hw_read(HW_SP_STATUS) & SP_STATUS_BUSY_BITS) != 0;
}

/* Starts an SP DMA: direction 0 reads SP memory into dram (WR_LEN), else writes dram to SP memory (RD_LEN); -1 when busy. */
int32_t __osSpDma(int32_t direction, uint32_t sp_addr, void *dram, uint32_t length)
{
    if (__osSpDeviceBusy())
        return -1;
    nat_hw_write(HW_SP_MEM_ADDR, sp_addr);
    nat_hw_write_ptr(HW_SP_DRAM_ADDR, dram);
    if (direction == 0)
        nat_hw_write(HW_SP_WR_LEN, length - 1u);
    else
        nat_hw_write(HW_SP_RD_LEN, length - 1u);
    return 0;
}

int32_t osDpIsBusy(void)
{
    return (nat_hw_read(HW_DPC_STATUS) & DPC_STATUS_DMA_BUSY) != 0;
}

int32_t __osAiDeviceBusy(void)
{
    return (nat_hw_read(HW_AI_STATUS) & AI_STATUS_FULL) != 0;
}

int32_t __osSiDeviceBusy(void)
{
    return (nat_hw_read(HW_SI_STATUS) & SI_STATUS_BUSY_BITS) != 0;
}

/* ------------------------------------------------------------------------------------------------------------- PI */
static int32_t pi_device_busy(void)
{
    return (nat_hw_read(HW_PI_STATUS) & PI_STATUS_BUSY_BITS) != 0;
}

static void pi_wait_idle(void)
{
    while (nat_hw_read(HW_PI_STATUS) & PI_STATUS_BUSY_BITS)
        ;
}

/* Power-on timing of both domains: the PI latency, pulse width, page size and release registers, type 7. */
void __osPiReadDeviceType(void)
{
    KPiHandle *dom1 = &k_pi_default[0];
    KPiHandle *dom2 = &k_pi_default[1];

    dom1->type = 7;
    dom1->latency = (uint8_t)nat_hw_read(HW_PI_DOM1_LAT);
    dom1->pulse = (uint8_t)nat_hw_read(HW_PI_DOM1_PWD);
    dom1->page_size = (uint8_t)nat_hw_read(HW_PI_DOM1_PGS);
    dom1->rel_duration = (uint8_t)nat_hw_read(HW_PI_DOM1_RLS);
    dom2->type = 7;
    dom2->latency = (uint8_t)nat_hw_read(HW_PI_DOM2_LAT);
    dom2->pulse = (uint8_t)nat_hw_read(HW_PI_DOM2_PWD);
    dom2->page_size = (uint8_t)nat_hw_read(HW_PI_DOM2_PGS);
    dom2->rel_duration = (uint8_t)nat_hw_read(HW_PI_DOM2_RLS);
}

/* Reads the word at a device address (-1 when the PI is busy). */
int32_t osPiRawReadIo(uint32_t dev_addr, uint32_t *data)
{
    if (pi_device_busy())
        return -1;
    *data = nat_cart_read32(dev_addr & CART_ADDRESS_MASK);
    return 0;
}

/* Writes the word at a device address (-1 when the PI is busy). */
int32_t osPiWriteWord(uint32_t dev_addr, uint32_t data)
{
    if (pi_device_busy())
        return -1;
    nat_cart_write32(dev_addr & CART_ADDRESS_MASK, data);
    return 0;
}

/* Waits for an idle PI, then reads the word at the cartridge base plus the offset. */
int32_t osPiReadWord(uint32_t dev_addr, uint32_t *data)
{
    pi_wait_idle();
    *data = nat_cart_read32((osRomBase | dev_addr) & CART_ADDRESS_MASK);
    return 0;
}

/* Waits for an idle PI and starts a DMA between the cartridge (base plus offset) and dram: direction 0 reads the cartridge
 * (WR_LEN), 1 writes it (RD_LEN), else -1. */
int32_t __osPiRawStartDma(int32_t direction, uint32_t dev_addr, void *dram, uint32_t size)
{
    pi_wait_idle();
    nat_hw_write_ptr(HW_PI_DRAM_ADDR, dram);
    nat_hw_write(HW_PI_CART_ADDR, (osRomBase | dev_addr) & CART_ADDRESS_MASK);
    if (direction == 0) {
        nat_hw_write(HW_PI_WR_LEN, size - 1u);
        return 0;
    }
    if (direction == 1) {
        nat_hw_write(HW_PI_RD_LEN, size - 1u);
        return 0;
    }
    return -1;
}

/* Programs the handle's domain timing into the PI registers that differ from the timing last programmed, and records it. */
static void pi_set_domain_timing(KPiHandle *handle)
{
    KPiHandle *current = __osPiDevList[handle->domain];

    if (handle->type == current->type)
        return;
    if (handle->domain == 0) {
        if (handle->latency != current->latency)
            nat_hw_write(HW_PI_DOM1_LAT, handle->latency);
        if (handle->page_size != current->page_size)
            nat_hw_write(HW_PI_DOM1_PGS, handle->page_size);
        if (handle->rel_duration != current->rel_duration)
            nat_hw_write(HW_PI_DOM1_RLS, handle->rel_duration);
        if (handle->pulse != current->pulse)
            nat_hw_write(HW_PI_DOM1_PWD, handle->pulse);
    } else {
        if (handle->latency != current->latency)
            nat_hw_write(HW_PI_DOM2_LAT, handle->latency);
        if (handle->page_size != current->page_size)
            nat_hw_write(HW_PI_DOM2_PGS, handle->page_size);
        if (handle->rel_duration != current->rel_duration)
            nat_hw_write(HW_PI_DOM2_RLS, handle->rel_duration);
        if (handle->pulse != current->pulse)
            nat_hw_write(HW_PI_DOM2_PWD, handle->pulse);
    }
    current->type = handle->type;
    current->latency = handle->latency;
    current->page_size = handle->page_size;
    current->rel_duration = handle->rel_duration;
    current->pulse = handle->pulse;
}

/* Sets the handle's domain timing and starts a DMA at the handle's base plus the offset (osEPiRawStartDma). */
int32_t osPiSetDeviceTiming(KPiHandle *handle, int32_t direction, uint32_t dev_addr, void *dram, uint32_t size)
{
    pi_wait_idle();
    pi_set_domain_timing(handle);
    nat_hw_write_ptr(HW_PI_DRAM_ADDR, dram);
    nat_hw_write(HW_PI_CART_ADDR, (handle->base_address | dev_addr) & CART_ADDRESS_MASK);
    if (direction == 0) {
        nat_hw_write(HW_PI_WR_LEN, size - 1u);
        return 0;
    }
    if (direction == 1) {
        nat_hw_write(HW_PI_RD_LEN, size - 1u);
        return 0;
    }
    return -1;
}

/* Sets the handle's domain timing, then writes the word at the handle's base plus the offset (osEPiRawWriteIo). */
int32_t __osEPiRawWriteIo(KPiHandle *handle, uint32_t dev_addr, uint32_t data)
{
    pi_wait_idle();
    pi_set_domain_timing(handle);
    nat_cart_write32((handle->base_address | dev_addr) & CART_ADDRESS_MASK, data);
    return 0;
}

/* Sets the handle's domain timing, then reads the word at the handle's base plus the offset (osEPiRawReadIo). */
int32_t __osEPiRawReadIo(KPiHandle *handle, uint32_t dev_addr, uint32_t *data)
{
    pi_wait_idle();
    pi_set_domain_timing(handle);
    *data = nat_cart_read32((handle->base_address | dev_addr) & CART_ADDRESS_MASK);
    return 0;
}

/* The PI manager's command queue (NULL before the manager exists). */
OSMesgQueue *osPiGetCmdQueue(void)
{
    if (!__osPiMgr.active)
        return NULL;
    return __osPiMgr.cmd_queue;
}

/* Creates the PI access lock: a one-message queue holding the token. */
void osPiInit(void)
{
    __osPiInitialized = 1;
    osCreateMesgQueue(&g_pi_access_queue, &g_pi_access_msg, 1);
    osJamMesg(&g_pi_access_queue, NULL, OS_MESG_NOBLOCK);
}

/* Takes the PI access token, waiting for it. */
void osPiGetAccess(void)
{
    OSMesg token;

    if (!__osPiInitialized)
        osPiInit();
    osRecvMesg(&g_pi_access_queue, &token, OS_MESG_BLOCK);
}

void osPiReleaseAccess(void)
{
    osJamMesg(&g_pi_access_queue, NULL, OS_MESG_NOBLOCK);
}

/* ------------------------------------------------------------------------------------------------- device manager */
/* registers the 64DD command sequence addresses (device addresses of the drive's buffer-manager registers) */
#define LEO_BM_CONTROL_ADDR 0x05000510u
#define LEO_BM_STATUS_ADDR 0x05000508u
#define LEO_BM_START 0x80000000u
#define LEO_BM_CLEAR 0x10000000u
#define LEO_BM_RESET 0x01000000u
#define LEO_BM_ERROR_BIT 0x02000000u
#define LEO_BLOCK_WAITING 0x1D
#define LEO_BLOCK_DONE 4
#define LEO_MASK_SET_OFF 0x100401u
#define LEO_MASK_SET_ON 0x100C01u

/* The 64DD block transfer of a handle of type 2 whose command is 0 or 1; returns after the command (and its completion message). */
static void run_64dd_command(KDevMgr *mgr, KIoMsg *msg)
{
    KPiHandle *info = msg->pi_handle;
    KLeoTransfer *transfer = &info->transfer;
    KLeoBlock *block = &transfer->block[transfer->block_num];
    OSMesg dummy;
    uint32_t reg;
    int32_t resume = 0;     /* the read of the first block repeats until the drive reports it */

    transfer->err_status = -1;
    if (transfer->state != 3)
        block->remaining_before = block->remaining_before - block->consumed;
    if (transfer->state == 2 && info->transfer.cmd_type == 0)
        resume = 1;
    osRecvMesg(mgr->acs_queue, &dummy, OS_MESG_BLOCK);
    __osResetGlobalIntMask(LEO_MASK_SET_OFF);
    __osEPiRawWriteIo(info, LEO_BM_CONTROL_ADDR, transfer->bm_ctl_shadow | LEO_BM_START);
    for (;;) {
        osRecvMesg(mgr->evt_queue, &dummy, OS_MESG_BLOCK);
        info = msg->pi_handle;
        transfer = &info->transfer;
        block = &transfer->block[transfer->block_num];
        if (block->status == LEO_BLOCK_WAITING) {
            __osEPiRawWriteIo(info, LEO_BM_CONTROL_ADDR, transfer->bm_ctl_shadow | LEO_BM_CLEAR);
            __osEPiRawWriteIo(info, LEO_BM_CONTROL_ADDR, transfer->bm_ctl_shadow);
            __osEPiRawReadIo(info, LEO_BM_STATUS_ADDR, &reg);
            if (reg & LEO_BM_ERROR_BIT)
                __osEPiRawWriteIo(info, LEO_BM_CONTROL_ADDR, transfer->bm_ctl_shadow | LEO_BM_RESET);
            block->status = LEO_BLOCK_DONE;
            nat_hw_write(HW_PI_STATUS, PI_STATUS_CLEAR_INTR);
            __osSetGlobalIntMask(LEO_MASK_SET_ON);
        }
        osJamMesg(msg->ret_queue, msg, OS_MESG_NOBLOCK);
        if (resume == 1) {
            if (msg->pi_handle->transfer.block[0].status == 0) {
                resume = 0;
                continue;
            }
        }
        break;
    }
    osJamMesg(mgr->acs_queue, NULL, OS_MESG_NOBLOCK);
    if (msg->pi_handle->transfer.block_num == 1)
        osYieldThread();
}

/* The device manager's thread body: serves the commands of the cmd queue for ever. A 64DD block command runs the drive
 * sequence; the other messages are DMAs through the manager's handlers or loopbacks. */
void osSpTaskLoad_full(KDevMgr *mgr)
{
    KIoMsg *msg;
    OSMesg dummy;

    for (;;) {
        int32_t result;

        osRecvMesg(mgr->cmd_queue, (OSMesg *)&msg, OS_MESG_BLOCK);
        if (msg->pi_handle != NULL && msg->pi_handle->type == DEVICE_TYPE_LEO &&
            (msg->pi_handle->transfer.cmd_type == 0 || msg->pi_handle->transfer.cmd_type == 1)) {
            run_64dd_command(mgr, msg);
            continue;
        }
        switch (msg->type) {
        case MESG_TYPE_DMAREAD:
            osRecvMesg(mgr->acs_queue, &dummy, OS_MESG_BLOCK);
            result = mgr->dma_handler(OS_READ, msg->dev_addr, msg->dram_addr, msg->size);
            break;
        case MESG_TYPE_DMAWRITE:
            osRecvMesg(mgr->acs_queue, &dummy, OS_MESG_BLOCK);
            result = mgr->dma_handler(OS_WRITE, msg->dev_addr, msg->dram_addr, msg->size);
            break;
        case MESG_TYPE_EDMAREAD:
            osRecvMesg(mgr->acs_queue, &dummy, OS_MESG_BLOCK);
            result = mgr->edma_handler(msg->pi_handle, OS_READ, msg->dev_addr, msg->dram_addr, msg->size);
            break;
        case MESG_TYPE_EDMAWRITE:
            osRecvMesg(mgr->acs_queue, &dummy, OS_MESG_BLOCK);
            result = mgr->edma_handler(msg->pi_handle, OS_WRITE, msg->dev_addr, msg->dram_addr, msg->size);
            break;
        case MESG_TYPE_LOOPBACK:
        case 13:
        case 14:
            osJamMesg(msg->ret_queue, msg, OS_MESG_NOBLOCK);
            result = -1;
            break;
        default:
            result = -1;
            break;
        }
        if (result != 0)
            continue;
        osRecvMesg(mgr->evt_queue, &dummy, OS_MESG_BLOCK);
        osJamMesg(msg->ret_queue, msg, OS_MESG_NOBLOCK);
        osJamMesg(mgr->acs_queue, NULL, OS_MESG_NOBLOCK);
    }
}
