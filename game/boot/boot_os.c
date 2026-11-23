/*
 * boot_os -- power on, and the host side of the machine's devices.
 *
 * The N64's CPU and RCP are native platform code: the threads, message queues, events, the clock and the hardware time are
 * game/native/nat_platform.c, the video interface and its manager, the RSP task interface, the PI manager and its DMA, the interrupt
 * and COMPARE registers and osInitialize are game/native/nat_hw.c. Every thread the game creates (osCreateThread) has a host
 * pthread that runs its function; exactly one runs at a time (a baton), and the baton moves only where libultra's
 * __osDispatchThread would run: a blocking osRecvMesg / osSendMesg, osStartThread / osSetThreadPri / osYieldThread / osStopThread /
 * osDestroyThread, a message that wakes a higher-priority thread, or a hardware event for a waiting higher-priority thread.
 * Priorities and FIFO order among equals are libultra's, so the game runs deterministically with the N64's scheduling.
 *
 * What this file keeps: the shadow stack of every thread (the emulated runtime's frame pointers, saved and restored at every
 * switch through the platform's thread hooks; the stacks are slices of the 256 KB scratch region), the PIF (the SI transfer of
 * the controller block: the joybus commands and the accessories of boot_pak.c), and boot_run, which hands the BootConfig hooks of
 * the host program (tools/playable, tools/sbs, the app) to the devices and starts the power-on thread.
 * Hardware time: the CPU is infinitely fast, so time passes only when every thread is waiting or one busy-waits (boot_os_spin).
 * COUNT starts at BOOT_COUNT0 (boot.h), as after the PIF boot, which decides whether osContInit waits for its 500 ms power-on deadline.
 *
 * ROM: 0x8000E4B0  __osSiRawStartDma
 */
#define _XOPEN_SOURCE 700
#include "boot.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_hw.h"
#include "native/nat_platform.h"
#include <stdio.h>
#include <string.h>

BootStats boot_stats;

/* ---- threads: the shadow stacks ------------------------------------------- */
#define MAXT 16                       /* the ROM creates 13 (with the MusyX pair) */
#define STACK_SLICE 0x3C00u            /* 15 KB per thread in the 256 KB scratch; the
                                          * bottom 8 KB is the power-on context's.
                                          * boot_os_stack_high_water() reports the
                                          * deepest use (the runner prints it) */
#define BOOT_STACK_TOP 0x80802000u     /* the power-on context's: the bottom slice of the scratch */

static OSThread g_boot_thread;         /* the power-on context: priority -1, the code the IPL3 jumps to */
static OSThread *g_threads[MAXT + 1];  /* by slot, for the high-water mark */

typedef struct ThreadRuntime {
    u32 sp, frame_top, frame_rom_sp, entry_sp;
    const PPPortInfo *port;
} ThreadRuntime;
static ThreadRuntime g_runtime[MAXT + 1];

static u32 stack_top_of(const OSThread *t)
{
    return t == &g_boot_thread ? BOOT_STACK_TOP : PP_STACK_TOP - (u32)(t->slot - 1) * STACK_SLICE;
}

static void thread_save(OSThread *t)
{
    ThreadRuntime *r;
    if (t->slot < 0 || t->slot > MAXT) return;
    r = &g_runtime[t->slot];
    r->sp = pp_sp; r->frame_top = pp_frame_top; r->frame_rom_sp = pp_frame_rom_sp;
    r->port = pp_cur_port; r->entry_sp = pp_cur_entry_sp;
}

static void thread_load(OSThread *t)
{
    const ThreadRuntime *r;
    if (t->slot < 0 || t->slot > MAXT) return;
    r = &g_runtime[t->slot];
    pp_sp = r->sp; pp_frame_top = r->frame_top; pp_frame_rom_sp = r->frame_rom_sp;
    pp_cur_port = r->port; pp_cur_entry_sp = r->entry_sp;
}

/* the first run of a thread: an empty shadow stack in its slice */
static void thread_start(OSThread *t)
{
    if (t->slot < 0 || t->slot > MAXT) gc_fatal("boot: too many threads");
    if (t != &g_boot_thread && PP_STACK_TOP - (u32)t->slot * STACK_SLICE < 0x80802000u) gc_fatal("boot: shadow stack slices exhausted");
    g_threads[t->slot] = t;
    pp_sp = stack_top_of(t);
    pp_frame_top = 0; pp_frame_rom_sp = 0; pp_cur_port = NULL; pp_cur_entry_sp = 0;
}

/* deepest shadow-stack use of any thread so far (bytes): the scratch starts zeroed, so the lowest non-zero byte of a slice is its
 * high-water mark */
u32 boot_os_stack_high_water(void)
{
    u32 worst = 0;
    for (int i = 1; i <= MAXT; i++) {
        u32 top, lo, a;
        if (!g_threads[i]) continue;
        top = stack_top_of(g_threads[i]);
        lo = top - STACK_SLICE;
        a = lo + 16;     /* the first words of a slice are the top of the stack of the thread below it (its entry frame), not this thread's use */
        while (a < top && pp_ld_u8(a) == 0) a++;
        if (top - a > worst) worst = top - a;
    }
    return worst;
}
u32 boot_os_stack_slice(void) { return STACK_SLICE; }

/* ---- the kernel API the hand ports and the host tools use ------------------ */
const char *boot_os_current_name(void) { return nat_thread_name(nat_thread_current()); }
void boot_os_dump(FILE *f) { nat_kernel_dump(f); }
u32 boot_os_field(void) { return nat_vi_count(); }
int boot_os_thread_count(void) { return nat_thread_count() - 1; }      /* not the power-on context */
void boot_os_spin(void) { nat_hw_step(); }
int boot_os_spin_in_field(void) { return nat_hw_step_in_field(); }
void boot_os_idle(void) { nat_hw_idle(); }
/* tools/sbs: the scheduling priority of thread t (0: the running one; else the address word of an OSThread of the model, which the tool
 * got from its own table) */
void boot_os_set_host_pri(u32 t, s32 pri) { osSetThreadPri(t != 0 ? (OSThread *)nat_map_host(t) : NULL, pri); }

/* tools/sbs (side by side with the emulator) replaces the play time of a buffer with the emulator's own AI timing model; NULL in
 * every other run */
u64 (*boot_os_ai_len_hook)(u32 len, u64 now, u64 dflt);
static u64 ai_len_hook(u32 len, u64 now, u64 dflt) { return boot_os_ai_len_hook ? boot_os_ai_len_hook(len, now, dflt) : dflt; }

/* ---- SI: the PIF (controllers) ------------------------------------------ */
/* __osSiRawStartDma 0x8000E4B0 (dir, buf): 64 bytes of the caller's block <-> PIF RAM; the SI interrupt follows (hardware event).
 * OS_WRITE (1): the command block goes to the PIF. OS_READ (0): the PIF runs the joybus commands and the block with the responses
 * comes back. Never busy -> 0.
 * Joybus (the PIF's own protocol, per channel, from byte 0): 0x00 skip channel, 0xFF padding, 0xFE end, else tx = b & 0x3F,
 * rx = next & 0x3F, tx command bytes, rx response bytes. Commands: 0x00 / 0xFF status -> {0x05, 0x00, pak}: a standard controller,
 * pak 0x02 = no Controller Pak (as every captured menu dump: dumps/m64ctl a1/c1, status words 00050200), 0x01 = an accessory
 * inserted (boot_pak_status); 0x01 read -> {buttons hi, lo, stick x, y}; 0x02 / 0x03 accessory read / write -> the accessory in
 * that controller (boot_pak.c: Controller Pak or Rumble Pak). No device (or no accessory for 0x02 / 0x03): rx byte |= 0x80.
 * The control byte (63) is cleared once the PIF ran the block. */
static const BootConfig *g_cfg;
static u8 g_pif[64];

static void pif_run(void)
{
    int ch = 0;
    for (int i = 0; i < 63 && ch < 6;) {
        u8 b = g_pif[i];
        if (b == 0xFE) break;
        if (b == 0xFF) { i++; continue; }
        if (b == 0x00) { ch++; i++; continue; }
        int tx = b & 0x3F, rx = g_pif[i + 1] & 0x3F;
        if (i + 2 + tx + rx > 63) break;
        u8 *cmd = &g_pif[i + 2], *res = &g_pif[i + 2 + tx];
        u16 btn = 0; s8 x = 0, y = 0; int present = ch < 4;
        if (g_cfg && g_cfg->hooks.pad && ch < 4) g_cfg->hooks.pad(g_cfg->hooks.user, ch, &btn, &x, &y, &present);
        if (!present || ch >= 4) {
            g_pif[i + 1] |= 0x80;
        } else if ((cmd[0] == 0x00 || cmd[0] == 0xFF) && rx >= 3) {
            res[0] = 0x05; res[1] = 0x00; res[2] = boot_pak_status(ch);
        } else if (cmd[0] == 0x01 && rx >= 4) {
            res[0] = (u8)(btn >> 8); res[1] = (u8)btn; res[2] = (u8)x; res[3] = (u8)y;
        } else if ((cmd[0] == 0x02 || cmd[0] == 0x03) && boot_pak_joybus(ch, cmd, tx, res, rx)) {
            /* answered by the accessory */
        } else {
            g_pif[i + 1] |= 0x80;   /* a command the controller does not answer */
        }
        i += 2 + tx + rx;
        ch++;
    }
    g_pif[63] = 0;
}

/* the PIF alone, for tools/gate/pak_selftest.c: run one 64-byte joybus block in place, as an OS_READ of __osSiRawStartDma does
 * after its write */
void boot_os_pif_exec(u8 *ram64)
{
    memcpy(g_pif, ram64, 64);
    pif_run();
    memcpy(ram64, g_pif, 64);
}

s32 __osSiRawStartDma(s32 direction, void *buffer)
{
    u8 *block = (u8 *)buffer;
    if (direction == OS_WRITE) {
        memcpy(g_pif, block, 64);
    } else {
        pif_run();
        memcpy(block, g_pif, 64);
        boot_stats.si_reads++;
    }
    nat_hw_si_started();
    return 0;
}

/* ---- the host's hooks, handed to the devices ----------------------------------- */
/* the timer list of libultra's timer code (boot_libultra.c: __osTimerList, a pointer to the head OSTimer: +0 next, +4 prev, +8 interval,
 * +0x10 value, +0x18 queue, +0x1C message): __osTimerServicesInit makes it an empty circular list */
#define TIMER_LIST_POINTER 0x8002C3F0u
static void timers_init(void)
{
    u32 head = pp_ld_u32(TIMER_LIST_POINTER);
    pp_st_u32(head + 4, head);
    pp_st_u32(head, pp_ld_u32(head + 4));
    pp_st_u32(head + 0x10, 0); pp_st_u32(head + 0x14, 0);
    pp_st_u32(head + 8, 0); pp_st_u32(head + 0xC, 0);
    pp_st_u32(head + 0x18, 0); pp_st_u32(head + 0x1C, 0);
}

void bl_timer_interrupt(void);          /* boot_libultra.c: __osTimerInterrupt */

static void present_hook(void *user, u32 framebuffer, const OSViMode *mode)
{
    (void)user;
    if (g_cfg && g_cfg->hooks.present) g_cfg->hooks.present(g_cfg->hooks.user, framebuffer, nat_map_n64(mode));
}
static void sp_task_hook(void *user, const OSScTask *task, u32 type)
{
    (void)user;
    if (g_cfg && g_cfg->hooks.sp_task) g_cfg->hooks.sp_task(g_cfg->hooks.user, nat_map_n64(&task->task_type), type);
}
/* the cartridge: the resources folder (boot_res.c). Its loader writes to an N64 address (the contract of the resource loaders); the
 * destination is a typed pointer here until that interface is typed. */
static int cart_read_hook(u32 rom, void *dst, u32 len) { return boot_res_pi_read(rom, nat_map_n64(dst), len); }
static int cart_read_word_hook(u32 rom, u32 *word)
{
    PP_FRAME(fp, 8);
    if (boot_res_pi_read(rom, fp, 4) != 0) return -1;
    *word = pp_ld_u32(fp);
    return 0;
}
static void stat_hook(NatHwStat what)
{
    switch (what) {
    case NAT_STAT_GFX_TASK: boot_stats.gfx_tasks++; break;
    case NAT_STAT_AUDIO_TASK: boot_stats.audio_tasks++; break;
    case NAT_STAT_SWAP: boot_stats.swaps++; break;
    case NAT_STAT_PI_DMA: boot_stats.pi_dmas++; break;
    }
}
static int retrace_hook(void *user, u32 field)
{
    (void)user;
    return g_cfg && g_cfg->hooks.retrace && g_cfg->hooks.retrace(g_cfg->hooks.user, field);
}
static void audio_hook(void *user, const void *buffer, u32 length)
{
    (void)user;
    if (g_cfg && g_cfg->hooks.audio) g_cfg->hooks.audio(g_cfg->hooks.user, nat_map_n64(buffer), length);
}

/* the legacy PI shim of the runtime (runtime/shims/shims.c: pp_shim_osPiStartDma) reads the cartridge through the host core's name for it */
__attribute__((weak)) int gc_pi_dma_to_rdram(u32 rom, u32 address, u32 size) { return boot_res_pi_read(rom, address, size); }

/* the listing of the kernel's registry entries is empty: the kernel is called by name (boot_adapters.c registers this list) */
const PPPortInfo *const boot_os_entries[] = { NULL };

/* ---- power on --------------------------------------------------------------- */
/* the code the IPL3 jumps to (bsp_entry: clear .bss, boot_main) runs as the thread of priority -1 */
void bsp_entry(void);
static void power_on_entry(void *arg)
{
    (void)arg;
    bsp_entry();
    /* a thread function that returns: libultra's __osCleanupThread -> osDestroyThread(NULL) */
    fprintf(stderr, "[boot] %s: entry returned (thread destroyed)\n", nat_thread_name(&g_boot_thread));
}

int boot_run(const BootConfig *cfg)
{
    static const NatKernelHooks kernel_hooks = { thread_start, thread_save, thread_load };
    static const NatHwDevices devices = { present_hook, sp_task_hook, cart_read_hook, cart_read_word_hook, bl_timer_interrupt, timers_init,
                                          stat_hook, NULL };
    static const NatHwHost host = { retrace_hook, audio_hook, NULL };

    g_cfg = cfg;
    boot_res_thread_name = boot_os_current_name;     /* names the thread in the cartridge log */
    if (boot_res_open(cfg->resources) != 0) return -1;
    pp_rt_init();
    pp_spin_hook = boot_os_spin;          /* ports' busy-waits hand on hardware time (pp_spin) */
    boot_install();
    if (boot_res_power_on() != 0) return -1;
    boot_pak_power_on();                             /* accessories inserted before power-on are no "change" */
    nat_kernel_set_hooks(&kernel_hooks);
    nat_hw_devices_set(&devices);
    nat_hw_host_set(&host);
    nat_ai_len_hook = ai_len_hook;
    nat_clock_set_origin(BOOT_COUNT0);
    /* the CPU starts at 0x80000400 (the IPL3 jumps there); the power-on context is a thread of priority -1 that never runs again once
     * the boot code starts the idle thread (osStartThread preempts it); this caller waits for the machine to halt */
    osCreateThread(&g_boot_thread, 0, power_on_entry, NULL, NULL, -1);
    osStartThread(&g_boot_thread);
    return nat_kernel_run() == 0 ? 0 : -1;
}
