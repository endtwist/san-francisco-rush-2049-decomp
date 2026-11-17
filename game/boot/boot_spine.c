/*
 * boot_spine — the game's own boot spine, the threads and the resource endpoints.
 *
 * Hand-ported from the ROM: 0x80000400 entry (clear .bss, sp = 0x80086A50, jump to boot_main);
 * 0x800020F0 boot_main (osInitialize, PI probe, idle thread id 1 priority 2); 0x800021A4 idle
 * thread (PI manager, own priority 0, main thread id 6 priority 4, then `b .`); 0x80002238
 * main thread (queues, scheduler, game code image, loader thread id 8 at 0x800AC75C priority
 * 3, sim thread id 5 at 0x800E7808 priority 7, game_late_init, sound_init, game thread id 7
 * at 0x800024FC priority 5, then waits for message 0xABE, audio_start and the
 * frame_event_dispatch loop); 0x800024FC game thread (FPU mode, then game_loop forever);
 * 0x80002540/2598/262C the decompressor lock (queue 0x8002F190); 0x80002660 / 0x800026C0 LZSS
 * and inflate under the lock; 0x800049F0 the FCSR write; 0x80001DFC the VI mode index from
 * osTvType; 0x800FD464 game_loop, the per-frame game-state dispatch. It also holds the two
 * host resource endpoints the decompressors end in (inflate_rom 0x80006814 and the LZSS
 * decoder 0x80004AFC): their output bytes come from the resources folder (boot_res.c) while
 * every RDRAM side effect the game can read afterwards (globals, heap calls, the return value)
 * is the ROM's.
 *
 * ROM: 0x80000400  bsp_entry
 * ROM: 0x800020F0  bsp_boot_main
 * ROM: 0x800021A4  bsp_idle
 * ROM: 0x80002238  bsp_main
 * ROM: 0x800024FC  bsp_game
 * ROM: 0x80002540  bsp_lock_init
 * ROM: 0x80001DFC  bsp_vi_mode_index
 * ROM: 0x800FD464  bsp_game_loop
 * ROM: 0x800AC75C  bsp_loader_thread
 * ROM: 0x800E7808  bsp_sim_thread
 */
#include "boot.h"
#include <stdio.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

/* boot_main's a0: whatever the IPL3 left in a0 when it jumped to 0x80000400.
 * It only travels as the idle / main / game threads' argument (stored in
 * their frames, never read as data). Every captured power-on has the game
 * past this point; 0 here. */
#define BOOT_A0 0u

/* 0x80000400 entry (asm): clear 0x58170 bytes from 0x8002E8E0, sp = 0x80086A50 */
void bsp_entry(void)
{
    pp_zero(0x8002E8E0u, 0x58170u);
    CV(0x800020F0u, "i", "boot_main", 1, A(BOOT_A0));
    /* boot_main returns only if osStartThread returned (it never does) */
}

/* boot_main 0x800020F0 */
void bsp_boot_main(u32 a0)
{
    PP_FRAME_ROM(fp, 0x68);
    pp_st_u32(fp + 0x68, a0);
    CV(0x80007E80u, "", "osInitialize", 0);
    pp_st_u32(fp + 0x60, 0x00FFB000u);
    pp_st_u32(fp + 0x64, 0);
    do {
        u32 i = pp_ld_u32(fp + 0x64);
        CI(0x800081D0u, "ii", "osPiReadIo", 2, A(pp_ld_u32(fp + 0x60)), A(fp + 0x20 + 4 * i));
        pp_st_u32(fp + 0x60, pp_ld_u32(fp + 0x60) + 4);
        pp_st_u32(fp + 0x64, i + 1);
    } while (pp_ld_u32(fp + 0x64) < 16);
    CV(0x80006F30u, "iiiiii", "osCreateThread", 6, A(0x80034BA0u), A(1), A(0x800021A4u),
       A(pp_ld_u32(fp + 0x68)), A(0x8002F660u + 0x190u), A(2));
    CV(0x80007080u, "i", "osStartThread", 1, A(0x80034BA0u));
}

/* idle thread 0x800021A4 */
void bsp_idle(u32 arg)
{
    PP_FRAME_ROM(fp, 0x20);
    pp_st_u32(fp + 0x20, arg);
    CV(0x80008210u, "iiii", "osCreatePiManager", 4, A(0x96), A(0x8002EE08u), A(0x8002EE20u), A(0xC8));
    CV(0x80008380u, "ii", "osSetThreadPri", 2, A(0), A(0));
    CV(0x80006F30u, "iiiiii", "osCreateThread", 6, A(0x80034D50u), A(6), A(0x80002238u),
       A(pp_ld_u32(fp + 0x20)), A(0x80030150u + 0x960u), A(4));
    CV(0x80007080u, "i", "osStartThread", 1, A(0x80034D50u));
    boot_os_idle();                            /* 0x80002218: b . */
}

/* 0x800049F0: ctc1 a0, $31 — the R4300 FCSR (0x01000E00: flush denormals,
 * trap invalid / divide-by-zero / overflow). CPU state, not memory: the
 * runtime models the traps it can hit (pp_fault "FPE"); nothing to store. */
void bsp_set_fpcsr(u32 v) { (void)v; }

/* 0x80001DFC: VI mode index for osTvType (0x80000300): NTSC 1 -> 0, PAL 0 -> 14, MPAL -> 28 */
u32 bsp_vi_mode_index(void)
{
    u32 tv = pp_ld_u32(0x80000300u);
    return tv == 1 ? 0 : tv == 0 ? 14 : 28;
}

/* main thread 0x80002238 */
void bsp_main(u32 arg)
{
    PP_FRAME_ROM(fp, 0x50);
    pp_st_u32(fp + 0x50, arg);
    pp_st_u32(fp + 0x2C, 0);
    CV(0x800049F0u, "i", "set_fpcsr", 1, A(0x01000E00u));
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80035410u), A(0x8002F140u), A(8));
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80035428u), A(0x8002F160u), A(8));
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x8002ECF8u), A(0x8002ED10u), A(0x3C));
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x8002ECC0u), A(0x8002ECD8u), A(8));
    u32 mode = CI(0x80001DFCu, "", "vi_mode_index", 0);
    CV(0x80000450u, "iiiii", "osCreateScheduler", 5, A(0x8002E8E8u), A(0x80033EA0u + 0x640u), A(0xC), A(mode), A(1));
    CV(0x80008460u, "ii", "osInvalICache", 2, A(0x80086A50u), A(0x8010FD80u - 0x80086A50u));
    CV(0x800084E0u, "ii", "osInvalDCache", 2, A(0x8010FD80u), A(0x801249F0u - 0x8010FD80u));
    CI(0x80006814u, "iii", "inflate_rom", 3, A(0x00B0CB10u), A(0x80086A50u), A(0));
    CV(0x80008590u, "ii", "bzero", 2, A(0x801249F0u), A(0x8017A640u - 0x801249F0u));
    CV(0x800005D4u, "iii", "osScAddClient", 3, A(0x8002E8E8u), A(fp + 0x30), A(0x8002ECF8u));
    CV(0x80006F30u, "iiiiii", "osCreateThread", 6, A(0x80034690u), A(8), A(0x800AC75Cu), A(0),
       A(0x8002F7F0u + 0x960u), A(3));
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80035440u), A(0x8002F180u), A(1));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80035440u), A(0), A(1));
    CV(0x80007080u, "i", "osStartThread", 1, A(0x80034690u));
    CV(0x80006F30u, "iiiiii", "osCreateThread", 6, A(0x80034840u), A(5), A(0x800E7808u), A(0),
       A(0x80031D70u + 0x960u), A(7));
    CV(0x80007080u, "i", "osStartThread", 1, A(0x80034840u));
    CV(0x800EEA7Cu, "", "game_late_init", 0);
    CV(0x800A4934u, "", "ui_dl_begin", 0);
    CV(0x80006F30u, "iiiiii", "osCreateThread", 6, A(0x800344E0u), A(7), A(0x800024FCu),
       A(pp_ld_u32(fp + 0x50)), A(0x80030AB0u + 0x12C0u), A(5));
    pp_st_u16(0x80142D90u, 0xABF);
    if (pp_ld_s8(0x8002B028u) == 0) CV(0x80007080u, "i", "osStartThread", 1, A(0x800344E0u));
    do {
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x8002ECF8u), A(fp + 0x2C), A(1));
    } while (pp_ld_s16(pp_ld_u32(fp + 0x2C)) != 0xABE);
    pp_st_u8(0x80035472u, 0);
    CI(0x800A48C8u, "", "ui_dl_end", 0);
    for (;;) CV(0x800EE5DCu, "", "frame_event_dispatch", 0);
}

/* game thread 0x800024FC */
void bsp_game(u32 arg)
{
    PP_FRAME_ROM(fp, 0x18);
    pp_st_u32(fp + 0x18, arg);
    CV(0x800049F0u, "i", "set_fpcsr", 1, A(0x01000E00u));
    for (;;) CI(0x800FD464u, "", "game_loop", 0);
}

/* ---- the decompressor lock --------------------------------------------- */
/* 0x80002540: create the lock (queue 0x8002F190, one token) */
void bsp_lock_init(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    pp_st_u8(0x8002B030u, 1);
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x8002F190u), A(0x8002F1A8u), A(1));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x8002F190u), A(0), A(0));
}
/* 0x80002598 (block): take the token; 1 taken, 0 busy (non-blocking) */
s32 bsp_lock_take(s32 block)
{
    PP_FRAME_ROM(fp, 0x20);
    pp_st_s32(fp + 0x20, block);
    if (pp_ld_s8(0x8002B030u) == 0) CV(0x80002540u, "", "decomp_lock_init", 0);
    if (block != 0) {
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x8002F190u), A(fp + 0x1C), A(1));
        return 1;
    }
    if ((s32)CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x8002F190u), A(fp + 0x1C), A(0)) == -1) return 0;
    return 1;
}
/* 0x8000262C: give it back */
void bsp_lock_give(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x8002F190u), A(0), A(0));
}
/* 0x80002660 lzss_decompress(rom, dst) */
s32 bsp_lzss(u32 rom, u32 dst)
{
    PP_FRAME_ROM(fp, 0x20);
    if (CI(0x80002598u, "i", "decomp_lock_take", 1, A(1)) == 0) return 0;
    pp_st_s32(fp + 0x1C, (s32)CI(0x80004AFCu, "ii", "lzss_decode", 2, A(rom), A(dst)));
    CV(0x8000262Cu, "", "decomp_lock_give", 0);
    return pp_ld_s32(fp + 0x1C);
}
/* 0x800026C0 inflate_decompress(rom, dst, alloc) */
s32 bsp_inflate(u32 rom, u32 dst, u32 alloc)
{
    PP_FRAME_ROM(fp, 0x20);
    if (CI(0x80002598u, "i", "decomp_lock_take", 1, A(1)) == 0) return 0;
    pp_st_s32(fp + 0x1C, (s32)CI(0x80006814u, "iii", "inflate_rom", 3, A(rom), A(dst), A(alloc)));
    CV(0x8000262Cu, "", "decomp_lock_give", 0);
    return pp_ld_s32(fp + 0x1C);
}

/* ---- host resource endpoints --------------------------------------------- */
/* inflate_rom 0x80006814 (rom, dst, alloc): DEFLATE stream at cartridge
 * `rom` -> dst; returns the byte count. ROM side effects reproduced:
 * 0x800354B8 = output pointer (dst at entry, dst + n at exit), 0x800354D0 =
 * rom, 0x800354B0 / 0x800354B4 = the 4 KB input window 0x80084A50,
 * 0x800354D4 = 1, the window's first DMA (osPiStartDma message on queue
 * 0x80035428, drained before return); alloc != 0: the 0x2EE0-byte work
 * area comes from the heap (0x800CC3C0 (0, 0x2EE0)) and goes back
 * (0x800960D4) — the same allocator calls in the same order. Not reproduced
 * (host decoder): the compressed bytes in the window and the decoder's
 * tables in the work area (scratch the game never reads back). */
s32 bsp_inflate_rom(u32 rom, u32 dst, u32 alloc)
{
    PP_FRAME_ROM(fp, 0x48);
    pp_st_u32(0x800354B8u, dst);
    pp_st_u32(0x800354D0u, rom);
    pp_st_u32(0x800354B0u, 0x80084A50u);
    pp_st_u32(0x800354B4u, 0x80084A50u);
    pp_st_u32(0x800354D4u, 1);
    CV(0x800084E0u, "ii", "osInvalDCache", 2, A(0x80084A50u), A(0x1000));
    u32 work = 0;
    if (alloc) work = CI(0x800CC3C0u, "ii", "heap_alloc_top", 2, A(0), A(0x2EE0));
    long n = boot_res_load_code(rom, dst);
    if (n < 0) n = boot_res_load_by_rom(rom, dst, 0);
    if (n < 0) gc_fatal("boot: inflate_rom 0x%06X -> 0x%08X: no data/code_%06X.bin and no resource with that ROM offset in the resources folder",
                        rom, dst, rom);
    pp_st_u32(0x800354B8u, dst + (u32)n);
    if (alloc) CV(0x800960D4u, "i", "heap_free_locked", 1, A(work));
    CV(0x80008460u, "ii", "osInvalICache", 2, A(dst), A((u32)n));
    (void)fp;
    return (s32)(pp_ld_u32(0x800354B8u) - dst);
}

/* 0x80004AFC (rom, dst): the LZSS decoder. The ROM double-buffers the
 * compressed stream through two 4 KB windows (0x80084A50 / 0x80085A50; the
 * refill 0x80004A10 waits for the pending PI DMA, starts the next one from
 * *(0x800354A0) into the other window, advances 0x800354A0 by 0x1000 and
 * toggles 0x80035480). The output bytes come from the resources folder; the
 * globals are left as the ROM leaves them: with C compressed bytes read
 * (MANIFEST column 7) there were R = ceil(C / 0x1000) refills, so
 * 0x800354A0 = rom + 0x1000 * (R + 1) and 0x80035480 = 1 ^ (R & 1).
 * Returns the bytes written. */
s32 bsp_lzss_decode(u32 rom, u32 dst)
{
    PP_FRAME_ROM(fp, 0x88); (void)fp;
    pp_st_u32(0x80035480u, 1);
    CV(0x800084E0u, "ii", "osInvalDCache", 2, A(0x80084A50u), A(0x1000));
    long n = boot_res_load_by_rom(rom, dst, 0);
    if (n < 0) gc_fatal("boot: LZSS 0x%06X -> 0x%08X: no resource with that ROM offset in the resources folder", rom, dst);
    long c = boot_res_consumed(rom);
    if (c <= 0) gc_fatal("boot: LZSS 0x%06X: the resources folder has no compressed size for it (MANIFEST.txt from an older "
                         "make_resources.py: rerun tools/playable/make_resources.py)", rom);
    u32 refills = (u32)((c + 0xFFF) / 0x1000);
    pp_st_u32(0x800354A0u, rom + 0x1000u * (refills + 1));
    pp_st_u32(0x80035480u, 1u ^ (refills & 1u));
    return (s32)n;
}

/* ---- game_loop 0x800FD464 ------------------------------------------------- */
/* One pass of the game thread: front end / attract, input, the play-state
 * machine and, in race states, the object / physics / effects / pad updates.
 * Globals (names from the callees): 0x801146EC s8 first-run flag,
 * 0x80142AFC frame counter, 0x801174B4 game state bits, 0x801174B8 the
 * previous state, 0x8002EB70 gfx tasks in flight (busy-wait), 0x80111958
 * frame count at the last menu-sound start, 0x801146E8 menu-loop sound
 * handle, 0x80149438 / 0x801497F4 <- 0x801497C8 (per-pass input latch). */
s32 bsp_game_loop(void)
{
    PP_FRAME_ROM(fp, 0x58);
    pp_st_u32(fp + 0x54, 0);
    if (pp_ld_s8(0x801146ECu) == 0) {
        pp_st_u32(0x80142AFCu, 0);
        pp_st_u8(0x801146ECu, 1);
    }
    if (pp_ld_u32(0x801174B4u) == pp_ld_u32(0x801174B8u)) {
        CV(0x800C9AE0u, "", "frame_submit_and_poll_inputs", 0);
    } else {
        /* wait until no gfx task is in flight (lh / bnel spin: interrupts run) */
        while (pp_ld_s16(0x8002EB70u) != 0) boot_os_spin();
        pp_st_u32(0x80149438u, 0);
        CV(0x800EDDC0u, "", "gfx_frame_begin", 0);
        pp_st_u32(0x801497F4u, pp_ld_u32(0x801497C8u));
        CV(0x800C997Cu, "", "process_inputs", 0);
    }
    {
        /* seconds since the menu sound started: (frameCount - start) as an
         * unsigned count (cvt.s.w + 2^32 if negative) * 0x8002AFB8 */
        u32 d = pp_ld_u32(0x8002E8E8u + 0x27C) - pp_ld_u32(0x80111958u);
        f32 f = (f32)(s32)d;
        if ((s32)d < 0) f = f + 4294967296.0f;
        f32 secs = f * pp_ld_f32(0x8002AFB8u);
        if (300.0f < secs) {
            if ((pp_ld_u32(0x801174B4u) & 0x4000000Fu) == 0) {
                if (pp_ld_u32(0x801146E8u) == 0)
                    pp_st_u32(0x801146E8u, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x801146C4u), A(1)));
                goto after_sound;
            }
        }
        if (pp_ld_u32(0x801146E8u) != 0) {
            CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x801146E8u)));
            pp_st_u32(0x801146E8u, 0);
        }
    }
after_sound:
    CV(0x800CA3B4u, "", "playgame_state_change", 0);
    u32 st = pp_ld_u32(0x801174B4u);
    if (st & 0x7C03FFFEu) {
        CV(0x800FD238u, "", "fe_screen_dispatch", 0);
        st = pp_ld_u32(0x801174B4u);
    }
    if ((st & (1u << 21)) || (st & (1u << 22))) {   /* sll 10 / sll 9: bits 21, 22 */
        CV(0x800DB81Cu, "", "RaceStateMachine_Update", 0);
        if (pp_ld_u32(0x801170FCu) != 0) {
            CV(0x800F733Cu, "", "UpdateActiveObjects", 0);
            CV(0x800B0868u, "", "PhysicsObjectList_Update", 0);
            CV(0x800B811Cu, "", "view_records_update", 0);
            CV(0x800A04C4u, "i", "ui_frame_draw", 1, A(0));
            pp_st_u32(fp - 0x8C, 0);   /* 0x800A04C4 (frame 0x100) saves the game thread s3 (0) at its sp + 0x5C = ROM sp - 0xA4; shadow - 0x8C: the generated dispatcher 0x800FD238 keeps no 0x18 ROM frame. Read as alpha residue by 0x8038A820 */
            return 1;   /* the ROM returns 1 here without the frame-counter increment */
        }
    }
    st = pp_ld_u32(0x801174B4u);
    if (st & 0x03FC0000u) {
        CV(0x800FBF88u, "", "race_state_update", 0);
        st = pp_ld_u32(0x801174B4u);
    }
    if (st == pp_ld_u32(0x801174B8u)) {
        CV(0x800FBC30u, "", "controller_missing_ticker", 0);
        CV(0x800F733Cu, "", "UpdateActiveObjects", 0);
        CV(0x800B0868u, "", "PhysicsObjectList_Update", 0);
        CV(0x800B811Cu, "", "view_records_update", 0);
        CV(0x800A04C4u, "i", "ui_frame_draw", 1, A(0));
        pp_st_u32(fp - 0x8C, 0);   /* 0x800A04C4 (frame 0x100) saves the game thread s3 (0) at its sp + 0x5C = ROM sp - 0xA4; shadow - 0x8C: the generated dispatcher 0x800FD238 keeps no 0x18 ROM frame. Read as alpha residue by 0x8038A820 */
        pp_st_u32(fp + 0x54, 1);
    }
    pp_st_u32(0x80142AFCu, pp_ld_u32(0x80142AFCu) + 1);
    return pp_ld_s32(fp + 0x54);
}

/* ---- the loader thread 0x800AC75C (id 8, pri 3) ---------------------------- */
/* Waits for a load request on 0x80156BB0, runs the resource loader
 * 0x80097164 on the slot index at 0x801569AC (passed in $fp: IPA), then
 * signals 0x80035440 (the requester waits there). */
void bsp_loader_thread(u32 arg)
{
    PP_FRAME_ROM(fp, 0x48);
    pp_st_u32(fp + 0x48, arg);
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80156BB0u), A(0x80156BD4u), A(1));
    CV(0x80008380u, "ii", "osSetThreadPri", 2, A(0x80034690u), A(3));
    for (;;) {
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x80156BB0u), A(fp + 0x44), A(1));
        CV(0x80097164u, "i", "res_load", 1, A(pp_ld_u32(0x801569ACu)));
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80035440u), A(0), A(1));
    }
}

/* ---- pad read 0x800E73D8 (sim thread, once per retrace) --------------------- */
/* Under the pad lock (queue 0x801497D0, created on first use): every 30th
 * call re-query the controllers (status -> 0x80149440, then 0x800A43FC);
 * start a read on the SI queue 0x80035458; on success fetch the pads and
 * fill the per-controller records 0x80156CF0 (16 bytes each: +0 s8
 * connected, +4 u32 button bits in the order of the mask table 0x8011FAD4
 * (19 entries), +8 s8 x, +9 s8 y, +10..13 0), then 0x800E7134. 1 if read. */
s32 bsp_pad_read(void)
{
    PP_FRAME_ROM(fp, 0x78);
    if (pp_ld_s8(0x8011194Cu) == 0) {
        pp_st_u8(0x8011194Cu, 1);
        CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x801497D0u), A(0x801527E4u), A(1));
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
    }
    pp_st_u32(fp + 0x74, 0);
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x801497D0u), A(fp + 0x4C), A(1));
    const u32 q = 0x80035458u;
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(q), A(fp + 0x74), A(0));
    u8 c = (u8)(pp_ld_u8(0x80111964u) + 1);
    pp_st_u8(0x80111964u, c);
    if (c == 30) {
        CI(0x80009730u, "i", "osContStartQuery", 1, A(q));
        pp_st_u8(0x80111964u, 0);
        do {
            CI(0x80007270u, "iii", "osRecvMesg", 3, A(q), A(fp + 0x74), A(1));
        } while (pp_ld_s16(pp_ld_u32(fp + 0x74)) != 5);
        CV(0x800097ACu, "i", "osContGetQuery", 1, A(0x80149440u));
        CV(0x800A43FCu, "", "pak_insert_poll", 0);
    }
    if (CI(0x800097D0u, "i", "osContStartReadData", 1, A(q)) != 0) {
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
        return 0;
    }
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(q), A(fp + 0x74), A(1));
    CV(0x80009854u, "i", "osContGetReadData", 1, A(fp + 0x54));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
    u32 st = 0x80149440u, rec = 0x80156CF0u, pad = fp + 0x54;
    for (; rec != 0x80156D30u; rec += 16, pad += 6, st += 4) {
        int connected = !(pp_ld_u8(st + 3) & 8) && !(pp_ld_u8(pad + 4) & 8);
        if (connected) { if (pp_ld_s8(rec) == 0) pp_st_u8(rec, 1); }
        else if (pp_ld_s8(rec) != 0) pp_st_u8(rec, 0);
        if (pp_ld_s8(rec) == 0) {
            pp_st_u8(pad + 3, 0);
            pp_st_u16(pad, 0);
            pp_st_u8(pad + 2, pp_ld_u8(pad + 3));
        }
        pp_st_u32(rec + 4, 0);
        s8 y = pp_ld_s8(pad + 3);
        u16 b = pp_ld_u16(pad);
        u32 tab = 0x8011FAD4u;
        for (u32 i = 0; i != 19; i++, tab += 4)
            if (pp_ld_u32(tab) & b) pp_st_u32(rec + 4, pp_ld_u32(rec + 4) | (1u << i));
        pp_st_u8(rec + 8, pp_ld_u8(pad + 2));
        pp_st_s8(rec + 9, y);
        pp_st_u8(rec + 10, 0); pp_st_u8(rec + 11, 0); pp_st_u8(rec + 12, 0); pp_st_u8(rec + 13, 0);
    }
    CV(0x800E7134u, "", "pad_process", 0);
    return 1;
}

/* ---- the sim thread 0x800E7808 (id 5, pri 7) --------------------------------- */
/* A scheduler client (queue 0x8017A498, 8 slots): per retrace message it
 * drains the queue, reads the pads and, when 0x801525F0 is set, runs one
 * race simulation step (0x800E6AF8). */
void bsp_sim_thread(u32 arg)
{
    PP_FRAME_ROM(fp, 0x40);
    pp_st_u32(fp + 0x40, arg);
    pp_st_u32(fp + 0x34, 0);
    CV(0x800049F0u, "i", "set_fpcsr", 1, A(0x01000E00u));
    const u32 q = 0x8017A498u;
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(q), A(0x8017A4B8u), A(8));
    CV(0x800E7710u, "", "pad_init", 0);
    pp_st_u16(0x801525F0u, 0);
    CV(0x800E762Cu, "i", "race_clock_preset", 1, A(0));
    CV(0x800005D4u, "iii", "osScAddClient", 3, A(0x8002E8E8u), A(fp + 0x38), A(q));
    for (;;) {
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(q), A(fp + 0x34), A(1));
        while ((s32)CI(0x80007270u, "iii", "osRecvMesg", 3, A(q), A(fp + 0x34), A(0)) != -1) { }
        if (CI(0x800E73D8u, "", "pad_read", 0) == 0) continue;
        if (pp_ld_u16(0x801525F0u) == 0) continue;
        CV(0x800E6AF8u, "", "race_sim_step", 0);
    }
}

/* ---- resource request 0x80097798 ------------------------------------------- */
/* (id, reload, async, heapKind (s8), arena [stack arg]) -> slot index.
 * reload == 0: an already-loaded slot for (id, heapKind) is reused
 * (0x80097694; slot byte +3 set -> 0x800965BC on it). Otherwise the first
 * free slot of the 64 at 0x80156D38 (20 bytes: +0 loaded, +1, +2, +4 flags,
 * +5 heapKind, +6 id, +8 handle (0x8009731C), +0xC data) gets a buffer of
 * the resource's size (0x8002E580[id], rounded up to 32) from the arena
 * (heapKind != 0: 0x800974EC, else 0x80097470), 0x800972C4 marks it, then
 * the loader runs: async -> wait for the loader thread to be idle
 * (0x80035440), post the slot (0x801569AC) to it (0x80156BB0); else
 * 0x80097164 here. ["audio_frame_sync" in the musyx batch: the resource
 * loader's front end.] */
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, u32 arena)
{
    PP_FRAME_ROM(fp, 0x70);
    pp_st_u32(fp + 0x78, async);
    if (reload == 0) {
        s32 v = (s32)CI(0x80097694u, "ii", "res_slot_find", 2, A(id), A((u32)(s32)(s8)kind));
        if (v >= 0) {
            if (pp_ld_s8(0x80156D3Bu + (u32)v * 20u) != 0) {
                pp_st_s32(fp + 0x6C, v);
                CV(0x800965BCu, "i", "res_models_mirror_apply", 1, A((u32)v));
            }
            return v;
        }
    }
    s32 slot = -1;
    u32 s = 0x80156D38u;
    for (s32 i = 0; i != 0x40; i++, s += 0x14) {
        if (pp_ld_u32(s + 0xC) != 0) continue;
        pp_st_u8(s + 0, 0); pp_st_u8(s + 1, 0); pp_st_u8(s + 2, 0); pp_st_u8(s + 4, 0);
        pp_st_u8(s + 6, (u8)id);
        pp_st_u8(s + 5, (u8)kind);
        u32 size = (pp_ld_u32(0x8002E580u + id * 4u) + 0x1Fu) & ~0x1Fu;
        pp_st_u32(fp + 0x40, s); pp_st_s32(fp + 0x50, i);
        u32 p = (kind & 0xFF) != 0 ? CI(0x800974ECu, "ii", "heap_handle_alloc", 2, A(arena), A(size))
                                   : CI(0x80097470u, "ii", "heap_alloc", 2, A(arena), A(size));
        pp_st_u32(s + 0xC, p);
        pp_st_u32(s + 8, CI(0x8009731Cu, "i", "heap_block_size", 1, A(pp_ld_u32(s + 0xC))));
        CV(0x800972C4u, "i", "res_slot_type_init", 1, A((u32)i));
        slot = i;
        break;
    }
    if (slot < 0)
        gc_fatal("boot: resource_request(%u): all 64 slots busy (the ROM returns an undefined v0 here)", id);
    if (async) {
        pp_st_s32(fp + 0x6C, slot);
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x80035440u), A(fp + 0x44), A(1));
        pp_st_s32(0x801569ACu, slot);
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80156BB0u), A(0), A(1));
    } else {
        pp_st_s32(fp + 0x6C, slot);
        CV(0x80097164u, "i", "res_load", 1, A((u32)slot));
    }
    return slot;
}

/* 0x80001350 [viTickStart]: restart the frame-time measure: last tick =
 * tick counter (0x8002EB64), delta = elapsed = 2 fields of seconds */
void bsp_vi_tick_start(void)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x24, CI(0x800071D0u, "i", "osSetIntMask", 1, A(1)));
    pp_st_u32(0x8002EBA4u, pp_ld_u32(0x8002EB64u));
    f32 f20 = 2.0f * pp_ld_f32(0x8002AFB8u);
    pp_st_f32(0x8002EB94u, f20);
    pp_st_f32(0x8002EB90u, f20);
    CI(0x800071D0u, "i", "osSetIntMask", 1, A(pp_ld_u32(fp + 0x24)));
}
