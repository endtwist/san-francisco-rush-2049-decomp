/*
 * boot_sched — the game's RCP scheduler.
 *
 * The libultra-style "sched" module at 0x80000450..0x80001350, hand-ported from the ROM,
 * named after the libultra scheduler it follows (osCreateScheduler, __scMain, ...).
 * OSSched (sc) layout: +0x000 retrace message type (1), +0x020 pre-NMI message type (4), +0x040
 * interruptQ (buffer +0x58, 8), +0x078 cmdQ (buffer +0x90, 8), +0x0B0 OSThread, +0x260
 * client list, +0x264 audio list head, +0x268 gfx list head, +0x26C audio tail, +0x270 gfx
 * tail, +0x274 current RSP task, +0x278 current RDP task, +0x27C frame count, +0x280 doAudio.
 * OSScTask (t): +0 next, +4 state, +8 flags, +0xC framebuffer, +0x10 OSTask, +0x38 / +0x3C RDP
 * output buffer and size pointer, +0x50 msgQ, +0x54 msg.
 * Globals: 0x8002EB70 gfx tasks in flight (game_loop spins on it), 0x8002AFA4 pending
 * framebuffer, 0x8002AFA8 frame count of the last swap, 0x8002AFA0 last audio task,
 * 0x8002EB78 audio start time (u64), 0x8002EB80 retrace time (u64), 0x8002E8E0 gfx start time
 * (u64), 0x80124F70 RDP time of the last gfx task. Every function keeps the ROM's frame size so
 * locals passed by address (osRecvMesg message slots) sit where the ROM has them.
 *
 * ROM: 0x80000450  osCreateScheduler
 * ROM: 0x8000063C  __scMain
 * ROM: 0x80000880  __scHandleRetrace
 * ROM: 0x80000950  __scHandleRSP
 * ROM: 0x80000ACC  __scHandleRDP
 * ROM: 0x80000BA4  __scTaskReady
 * ROM: 0x80000C54  __scTaskComplete
 * ROM: 0x80000D6C  __scAppendList
 * ROM: 0x80000E20  __scExec
 * ROM: 0x80000F88  __scYield
 * ROM: 0x80000FE8  __scSchedule
 * ROM: 0x80001D60  vi_mode_tick
 */
#include "boot.h"
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define G_TASKCOUNT   0x8002EB70u
#define G_PENDING_FB  0x8002AFA4u
#define G_LASTSWAP    0x8002AFA8u
#define G_AUDIOTASK   0x8002AFA0u
#define G_AUDIOTIME   0x8002EB78u
#define G_RETRACETIME 0x8002EB80u
#define G_GFXTIME     0x8002E8E0u
#define G_RDPTIME     0x80124F70u

u32 bs_task_ready(u32 sc, u32 t);
s32 bs_schedule(u32 sc, u32 spp, u32 dpp, s32 avail);
void bs_exec(u32 sc, u32 sp, u32 dp);
s32 bs_task_complete(u32 sc, u32 t);
void bs_vi_mode_tick(void);

/* osCreateScheduler 0x80000450 (sc, stack, priority, viModeIndex u8, numFields u8) */
void bs_create_scheduler(u32 sc, u32 stack, s32 pri, u32 mode, u32 fields)
{
    PP_FRAME_ROM(fp, 0x20); (void)fp;
    pp_st_u16(G_TASKCOUNT, 0);
    pp_st_u32(sc + 0x274, 0); pp_st_u32(sc + 0x278, 0); STR(gc_aud_sched, sc, client_list, 0); pp_st_u32(sc + 0x27C, 0);
    STR(gc_aud_sched, sc, aud_head, 0); STR(gc_aud_sched, sc, gfx_head, 0); STR(gc_aud_sched, sc, aud_tail, 0); STR(gc_aud_sched, sc, gfx_tail, 0);
    pp_st_u16(sc + 0x00, 1);
    pp_st_u16(sc + 0x20, 4);
    rom_osCreateMesgQueue(sc + 0x40, sc + 0x58, 8);
    rom_osCreateMesgQueue(sc + 0x78, sc + 0x90, 8);
    osCreateViManager(0xFE);
    osViSetMode((mode & 0xFF) * 0x50u + 0x8002B1B0u);
    osViBlack(1);
    rom_osSetEventMesg(4, sc + 0x40, 0x29B);
    rom_osSetEventMesg(9, sc + 0x40, 0x29C);
    rom_osSetEventMesg(0xE, sc + 0x40, 0x29D);
    rom_osSetEventMesg(0, sc + 0x40, 0x29E);
    rom_osViSetEvent(sc + 0x40, 0x29A, fields & 0xFF);
    osCreateThread(sc + 0xB0, 4, 0x8000063Cu, sc, stack, pri);
    osStartThread(sc + 0xB0);
}

/* __scSchedule-and-run 0x80000780 [func_80000780]: drain the command queue
 * into the task lists, then yield the RSP to audio or start what can run */
void bs_main_cmd(u32 sc)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x1C, 0);
    pp_st_u32(fp + 0x18, 0);
    while (rom_osRecvMesg(sc + 0x78, fp + 0x24, 0) != -1)
        __scAppendList(sc, pp_ld_u32(fp + 0x24));
    if (LDR(gc_aud_sched, sc, running) != 0 && LDR(gc_aud_sched, sc, aud_head) != 0 && pp_ld_u32(sc + 0x274) != 0) {
        __scYield(sc);
        return;
    }
    s32 st = (pp_ld_u32(sc + 0x274) == 0) << 1 | (pp_ld_u32(sc + 0x278) == 0);
    pp_st_s32(fp + 0x20, st);
    if (__scSchedule(sc, fp + 0x1C, fp + 0x18, st) != pp_ld_s32(fp + 0x20))
        __scExec(sc, pp_ld_u32(fp + 0x1C), pp_ld_u32(fp + 0x18));
}

/* __scHandleRetrace 0x80000880 [sched_on_retrace] */
void bs_on_retrace(u32 sc)
{
    PP_FRAME_ROM(fp, 0x30);
    pp_st_u32(fp + 0x20, 0);
    pp_st_u32(fp + 0x1C, 0);
    pp_st_u32(sc + 0x27C, pp_ld_u32(sc + 0x27C) + 1);
    if (LD(pending_fb) != 0 && pp_ld_u32(sc + 0x27C) - LD(lastswap) >= 2u) {
        osViSwapBuffer(LD(pending_fb));
        display_mode_tick();
        ST(lastswap, pp_ld_u32(sc + 0x27C));
        ST(pending_fb, 0);
    }
    u32 c = LDR(gc_aud_sched, sc, client_list);
    pp_st_u32(fp + 0x28, c);
    while (c != 0) {
        rom_osSendMesg(pp_ld_u32(c + 4), sc, 0);
        c = pp_ld_u32(pp_ld_u32(fp + 0x28));
        pp_st_u32(fp + 0x28, c);
    }
}

static void schedule_tail(u32 sc, u32 fp, u32 o_sp, u32 o_dp, u32 o_av)
{
    s32 st = (pp_ld_u32(sc + 0x274) == 0) << 1 | (pp_ld_u32(sc + 0x278) == 0);
    pp_st_s32(fp + o_av, st);
    if (__scSchedule(sc, fp + o_sp, fp + o_dp, st) != pp_ld_s32(fp + o_av))
        __scExec(sc, pp_ld_u32(fp + o_sp), pp_ld_u32(fp + o_dp));
}

/* __scHandleRSP 0x80000950 [func_80000950] */
void bs_handle_rsp(u32 sc)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x20, 0);
    pp_st_u32(fp + 0x1C, 0);
    u32 t = pp_ld_u32(sc + 0x274);
    pp_st_u32(fp + 0x24, t);
    pp_st_u32(sc + 0x274, 0);
    if ((pp_ld_u32(t + 4) & 0x10) && osSpTaskYielded(t + 0x10) != 0) {
        pp_st_u32(t + 4, pp_ld_u32(t + 4) | 0x20);
        if ((pp_ld_u32(t + 8) & 7) == 3) {
            pp_st_u32(t, LDR(gc_aud_sched, sc, gfx_head));
            STR(gc_aud_sched, sc, gfx_head, t);
            if (LDR(gc_aud_sched, sc, gfx_tail) == 0) STR(gc_aud_sched, sc, gfx_tail, t);
        }
    } else {
        /* the ROM tests flags & 0x40 and type == 2 here; both paths continue alike */
        pp_st_u32(t + 4, pp_ld_u32(t + 4) & ~2u);
        __scTaskComplete(sc, t);
    }
    schedule_tail(sc, fp, 0x20, 0x1C, 0x18);
}

/* __scHandleRDP 0x80000ACC [func_80000ACC] */
void bs_handle_rdp(u32 sc)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x20, 0);
    pp_st_u32(fp + 0x1C, 0);
    u32 t = pp_ld_u32(sc + 0x278);
    pp_st_u32(fp + 0x24, t);
    pp_st_u32(sc + 0x278, 0);
    pp_st_u32(t + 4, pp_ld_u32(t + 4) & ~1u);
    __scTaskComplete(sc, t);
    schedule_tail(sc, fp, 0x20, 0x1C, 0x18);
}

/* __scTaskReady 0x80000BA4 [func_80000BA4]: t if its framebuffer may be drawn */
u32 bs_task_ready(u32 sc, u32 t)
{
    PP_FRAME_ROM(fp, 0x30); (void)fp;
    if (t == 0) return 0;
    u32 cur = osViGetCurrentFramebuffer();
    u32 nxt = osViGetNextFramebuffer();
    if (nxt != cur) return 0;
    if (LD(pending_fb) != 0 && pp_ld_u32(sc + 0x27C) - LD(lastswap) < 2u) return 0;
    return t;
}

/* __scTaskComplete 0x80000C54 [sched_on_rdp_done] */
s32 bs_task_complete(u32 sc, u32 t)
{
    PP_FRAME_ROM(fp, 0x20);
    if (pp_ld_u32(t + 4) & 3) return 0;
    pp_st_s32(fp + 0x1C, rom_osSendMesg(pp_ld_u32(t + 0x50), pp_ld_u32(t + 0x54), 1));
    if (pp_ld_u32(t + 0x10) == 1) {
        pp_st_u16(G_TASKCOUNT, (u16)(LD(taskcount) - 1));
        u32 fl = pp_ld_u32(t + 8);
        if ((fl & 0x40) && (fl & 0x20)) {
            if (pp_ld_u32(sc + 0x27C) - LD(lastswap) >= 2u) {
                ST(lastswap, pp_ld_u32(sc + 0x27C));
                osViSwapBuffer(pp_ld_u32(t + 0xC));
                display_mode_tick();
            } else {
                ST(pending_fb, pp_ld_u32(t + 0xC));
            }
        }
    }
    return 1;
}

/* __scAppendList 0x80000D6C [func_80000D6C] (leaf; the ROM keeps the type in its 8-byte frame) */
void bs_append_list(u32 sc, u32 t)
{
    u32 type = pp_ld_u32(t + 0x10);
    if (type == 2) {
        if (LDR(gc_aud_sched, sc, aud_tail) != 0) pp_st_u32(LDR(gc_aud_sched, sc, aud_tail), t); else STR(gc_aud_sched, sc, aud_head, t);
        STR(gc_aud_sched, sc, aud_tail, t);
        STR(gc_aud_sched, sc, running, 1);
    } else {
        if (LDR(gc_aud_sched, sc, gfx_tail) != 0) pp_st_u32(LDR(gc_aud_sched, sc, gfx_tail), t); else STR(gc_aud_sched, sc, gfx_head, t);
        STR(gc_aud_sched, sc, gfx_tail, t);
    }
    pp_st_u32(t, 0);
    pp_st_u32(t + 4, pp_ld_u32(t + 8) & 3);
}

/* __scExec 0x80000E20 [sched_start_task] */
void bs_exec(u32 sc, u32 sp, u32 dp)
{
    PP_FRAME_ROM(fp, 0x20);
    if (sp != 0) {
        if (pp_ld_u32(sp + 0x10) == 2) {
            u64 t = rom_osGetTime();
            ST(audiotime, t);
            ST(cur_aud, sp);
        } else if (!(pp_ld_u32(sp + 4) & 0x20)) {
            pp_st_u32(G_GFXTIME, pp_ld_u32(G_RETRACETIME));
            ST(__osScRetraceTimeLo, LD(__osScFrameTimeLo));
        }
        CV(0x80007810u, "", "osWritebackDCacheAll", 0);
        pp_st_u32(sp + 4, pp_ld_u32(sp + 4) & ~0x30u);
        osSpTaskLoad(sp + 0x10);
        osSpTaskStartGo(sp + 0x10);
        pp_st_u32(sc + 0x274, sp);
        if (sp == dp) pp_st_u32(sc + 0x278, dp);
    }
    if (dp != 0 && dp != sp) {
        u32 sz = pp_ld_u32(dp + 0x3C);
        /* osDpSetNextBuffer(void *buf, u64 size): a1 is the u64's alignment pad */
        pp_st_s32(fp + 0x1C, osDpSetNextBuffer(pp_ld_u32(dp + 0x38), 0, pp_ld_u32(sz), pp_ld_u32(sz + 4)));
        pp_st_u32(sc + 0x278, dp);
    }
}

/* __scYield 0x80000F88 [func_80000F88] */
void bs_yield(u32 sc)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 t = pp_ld_u32(sc + 0x274);
    if (pp_ld_u32(t + 0x10) == 1) {
        pp_st_u32(t + 4, pp_ld_u32(t + 4) | 0x10);
        osSpTaskYield();
    }
}

/* __scSchedule 0x80000FE8 [func_80000FE8] (sc, *sp, *dp, availRCP) -> availRCP */
s32 bs_schedule(u32 sc, u32 spp, u32 dpp, s32 av0)
{
    PP_FRAME_ROM(fp, 0x28);
    s32 av = av0;
    u32 gfx = LDR(gc_aud_sched, sc, gfx_head);
    u32 aud = LDR(gc_aud_sched, sc, aud_head);
    pp_st_u32(fp + 0x20, gfx);
    pp_st_u32(fp + 0x1C, aud);
    if (LDR(gc_aud_sched, sc, running) != 0 && (av & 2)) {
        if (gfx != 0 && (pp_ld_u32(gfx + 8) & 0x10)) {
            pp_st_u32(spp, gfx);
            av &= ~2;
        } else {
            pp_st_u32(spp, aud);
            av &= ~2;
            STR(gc_aud_sched, sc, running, 0);
            STR(gc_aud_sched, sc, aud_head, pp_ld_u32(LDR(gc_aud_sched, sc, aud_head)));
            if (LDR(gc_aud_sched, sc, aud_head) == 0) STR(gc_aud_sched, sc, aud_tail, 0);
        }
    } else if (bs_task_ready(sc, gfx) != 0) {
        u32 kind = (pp_ld_u32(gfx + 8) & 7) - 1;   /* jump table 0x8002D4A4: 2,6,7 -> B; 3 -> A */
        if (kind == 2) {                           /* OS_SC_XBUS (RSP+RDP together) */
            if (pp_ld_u32(gfx + 4) & 0x20) {
                if (av & 2) {
                    pp_st_u32(spp, gfx);
                    av &= ~2;
                    if (pp_ld_u32(gfx + 4) & 1) {
                        pp_st_u32(dpp, gfx);
                        av &= ~1;
                        /* the ROM then compares sc->curRDPTask with gfx; no effect */
                    }
                    STR(gc_aud_sched, sc, gfx_head, pp_ld_u32(LDR(gc_aud_sched, sc, gfx_head)));
                    if (LDR(gc_aud_sched, sc, gfx_head) == 0) STR(gc_aud_sched, sc, gfx_tail, 0);
                }
            } else if (av == 3) {
                pp_st_u32(spp, gfx);
                pp_st_u32(dpp, pp_ld_u32(spp));
                av &= ~3;
                STR(gc_aud_sched, sc, gfx_head, pp_ld_u32(LDR(gc_aud_sched, sc, gfx_head)));
                if (LDR(gc_aud_sched, sc, gfx_head) == 0) STR(gc_aud_sched, sc, gfx_tail, 0);
            }
        } else if (kind == 1 || kind == 5 || kind == 6) {   /* OS_SC_DRAM / DP_ONLY variants */
            if (pp_ld_u32(gfx + 4) & 2) {
                if (av & 2) { pp_st_u32(spp, gfx); av &= ~2; }
            } else if ((pp_ld_u32(gfx + 4) & 1) && (av & 1)) {
                pp_st_u32(dpp, gfx);
                av &= ~1;
                STR(gc_aud_sched, sc, gfx_head, pp_ld_u32(LDR(gc_aud_sched, sc, gfx_head)));
                if (LDR(gc_aud_sched, sc, gfx_head) == 0) STR(gc_aud_sched, sc, gfx_tail, 0);
            }
        }
    }
    pp_st_s32(fp + 0x24, av);
    if (av != av0) {
        av = __scSchedule(sc, spp, dpp, av);
        pp_st_s32(fp + 0x24, av);
    }
    return av;
}

/* __scMain 0x8000063C [func_8000063C]: the scheduler thread (pri 0xC) */
void bs_main(u32 sc)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x20, sc);
    for (;;) {
        rom_osRecvMesg(sc + 0x40, fp + 0x24, 1);
        u32 m = pp_ld_u32(fp + 0x24) - 0x29Au;
        if (m >= 5) continue;
        switch (m) {
        case 0: {                                  /* 0x29A VI retrace */
            u64 t = rom_osGetTime();
            pp_st_u64(G_RETRACETIME, t);
            __scHandleRetrace(sc);
            sched_main_cmd(sc);
            break;
        }
        case 1:                                    /* 0x29B SP done */
            __scHandleRSP(sc);
            break;
        case 2: {                                  /* 0x29C DP done */
            u64 t = rom_osGetTime();
            ST(rdptime, (u32)(t - pp_ld_u64(G_GFXTIME)));
            __scHandleRDP(sc);
            break;
        }
        case 3: {                                  /* 0x29D pre-NMI: tell every client */
            u32 c = pp_ld_u32(sc + 0x260);
            pp_st_u32(fp + 0x1C, c);
            while (c != 0) {
                rom_osJamMesg(pp_ld_u32(c + 4), sc + 0x20, 1);
                c = pp_ld_u32(pp_ld_u32(fp + 0x1C));
                pp_st_u32(fp + 0x1C, c);
            }
            break;
        }
        case 4:                                    /* 0x29E SW1: run the command queue */
            sched_main_cmd(sc);
            break;
        }
    }
}

/* 0x80001D60 [func_80001D60]: after a swap, count down a pending VI mode change
 * (0x8002B010 s16 fields; 0x8002B014 the new OSViMode, 0x8002EBFC the old) */
void bs_vi_mode_tick(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    if (pp_ld_s16(0x8002B010u) == 0) return;
    s16 c = (s16)(pp_ld_s16(0x8002B010u) - 1);
    pp_st_u16(0x8002B010u, (u16)c);
    if (c != 0) return;
    if ((pp_ld_u32(LD(gViewportStruct) + 0x2C) & 0xFFFF) == (pp_ld_u32(pp_ld_u32(0x8002B014u) + 0x2C) & 0xFFFF))
        osViBlack(0);
    osViSetMode(pp_ld_u32(0x8002B014u));
    osViSetSpecialFeatures(0xAA);
}
