/*
 * boot_libultra — libultra controller (SI) and timer code of the ROM.
 *
 * Hand ports of the controller and timer functions: the SI access queue, the controller
 * request and read packing (__osPackRequestData, __osPackReadData), osContInit,
 * osContStartQuery / osContGetQuery, osContStartReadData / osContGetReadData, and the timer
 * list (__osSetTimerIntr, __osInsertTimer, osSetTimer, __osTimerInterrupt). The hardware
 * boundaries stay in boot_os.c: __osSiRawStartDma (the PIF), __osSetCompare (COMPARE),
 * osGetCount and __osDisableInt / __osRestoreInt.
 * Mirror data: __osContPifRam 0x80037AA0 (64 bytes, control word at +0x3C),
 * __osContLastCmd 0x80037AE0, __osMaxControllers 0x80037AE1, the SI access queue
 * 0x80037C98 (buffer 0x80037C90, created flag 0x8002C4B0), the eeprom timer queue 0x80037B08
 * (buffer 0x80037B20), __osContinitialized 0x8002C3B0, __osTimerList 0x8002C3F0 (pointer to the
 * head OSTimer) and __osTimerCounter 0x80037C60. OSTimer: +0 next, +4 prev, +8 interval (u64),
 * +0x10 value (u64), +0x18 mq, +0x1C msg.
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

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define PIFRAM     0x80037AA0u
#define LASTCMD    0x80037AE0u
#define MAXCONT    0x80037AE1u
#define TIMERLIST  0x8002C3F0u
#define TIMERCNT   0x80037C60u

/* ---- SI access ------------------------------------------------------------ */
/* __osSiCreateAccessQueue 0x8000E560 */
void bl_si_create_access(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    pp_st_u32(0x8002C4B0u, 1);
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80037C98u), A(0x80037C90u), A(1));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80037C98u), A(0), A(0));
}
/* __osSiGetAccess 0x8000E5B0 */
void bl_si_get_access(void)
{
    PP_FRAME_ROM(fp, 0x20);
    if (pp_ld_u32(0x8002C4B0u) == 0) CV(0x8000E560u, "", "__osSiCreateAccessQueue", 0);
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x80037C98u), A(fp + 0x1C), A(1));
}
/* __osSiRelAccess 0x8000E5F4 */
void bl_si_rel_access(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80037C98u), A(0), A(0));
}

/* ---- controller packets ------------------------------------------------- */
/* __osPackRequestData 0x80009658 (cmd): zero PIF RAM words 0..14, control
 * word = 1, per controller {FF 01 03 cmd FF FF FF FF}, then FE */
void bl_pack_request(u32 cmd)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 p;
    for (p = PIFRAM; p < 0x80037ADCu; p += 4) pp_st_u32(p, 0);
    pp_st_u32(PIFRAM + 0x3C, 1);
    const u8 blk[8] = { 0xFF, 1, 3, (u8)cmd, 0xFF, 0xFF, 0xFF, 0xFF };
    p = PIFRAM;
    for (u32 i = 0; (s32)i < pp_ld_u8(MAXCONT); i++, p += 8)
        for (int k = 0; k < 8; k++) pp_st_u8(p + (u32)k, blk[k]);
    pp_st_u8(p, 0xFE);
}
/* __osPackReadData 0x800098E0: {FF 01 04 01 FF FF FF FF} per controller */
void bl_pack_read(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 p;
    for (p = PIFRAM; p < 0x80037ADCu; p += 4) pp_st_u32(p, 0);
    pp_st_u32(PIFRAM + 0x3C, 1);
    const u8 blk[8] = { 0xFF, 1, 4, 1, 0xFF, 0xFF, 0xFF, 0xFF };
    p = PIFRAM;
    for (u32 i = 0; (s32)i < pp_ld_u8(MAXCONT); i++, p += 8)
        for (int k = 0; k < 8; k++) pp_st_u8(p + (u32)k, blk[k]);
    pp_st_u8(p, 0xFE);
}

/* __osContGetInitData 0x800095AC (u8 *bitpattern, OSContStatus *status) */
void bl_cont_get_init(u32 bitp, u32 status)
{
    u32 bits = 0, p = PIFRAM;
    for (u32 i = 0; (s32)i < pp_ld_u8(MAXCONT); i++, p += 8, status += 4) {
        /* the ROM copies the 8-byte block to its frame (lwl/lwr) and reads it there */
        u8 rx = pp_ld_u8(p + 2);
        u8 err = (u8)((rx & 0xC0) >> 4);
        pp_st_u8(status + 3, err);
        if (err == 0) {
            pp_st_u16(status, (u16)(pp_ld_u8(p + 5) << 8 | pp_ld_u8(p + 4)));
            bits = (bits | (1u << i)) & 0xFF;
            pp_st_u8(status + 2, pp_ld_u8(p + 6));
        }
    }
    pp_st_u8(bitp, (u8)bits);
}

/* osContInit 0x80009450 (mq, *bitpattern, *status) */
s32 bl_cont_init(u32 mq, u32 bitp, u32 status)
{
    PP_FRAME_ROM(fp, 0x70);
    if (pp_ld_u32(0x8002C3B0u) != 0) return 0;
    pp_st_u32(0x8002C3B0u, 1);
    u64 t = pp_call_l(0x800073B0u, "", "osGetTime", 0);
    pp_st_u64(fp + 0x60, t);
    if (t < 0x0165A0BCull) {                   /* 500 ms of 46.875 MHz counts */
        CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(fp + 0x28), A(fp + 0x6C), A(1));
        u64 d = 0x0165A0BCull - t;
        pp_call_i(0x8000E3D0u, "iiiiiiii", "osSetTimer", 8, A(fp + 0x40), A(0), A((u32)(d >> 32)), A((u32)d),
                  A(0), A(0), A(fp + 0x28), A(fp + 0x6C));
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(fp + 0x28), A(fp + 0x6C), A(1));
    }
    pp_st_u8(MAXCONT, 4);
    CV(0x80009658u, "i", "__osPackRequestData", 1, A(0));
    CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(1), A(PIFRAM));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(fp + 0x6C), A(1));
    pp_st_s32(fp + 0x68, (s32)CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(0), A(PIFRAM)));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(fp + 0x6C), A(1));
    CV(0x800095ACu, "ii", "__osContGetInitData", 2, A(bitp), A(status));
    pp_st_u8(LASTCMD, 0);
    CV(0x8000E560u, "", "__osSiCreateAccessQueue", 0);
    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80037B08u), A(0x80037B20u), A(1));
    return pp_ld_s32(fp + 0x68);
}

/* osContStartQuery 0x80009730 (mq) */
s32 bl_cont_start_query(u32 mq)
{
    PP_FRAME_ROM(fp, 0x20);
    CV(0x8000E5B0u, "", "__osSiGetAccess", 0);
    if (pp_ld_u8(LASTCMD) != 0) {
        CV(0x80009658u, "i", "__osPackRequestData", 1, A(0));
        CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(1), A(PIFRAM));
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(0), A(1));
    }
    pp_st_s32(fp + 0x1C, (s32)CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(0), A(PIFRAM)));
    pp_st_u8(LASTCMD, 0);
    CV(0x8000E5F4u, "", "__osSiRelAccess", 0);
    return pp_ld_s32(fp + 0x1C);
}
/* osContGetQuery 0x800097AC (status): the bitpattern goes to a dead local */
void bl_cont_get_query(u32 status)
{
    PP_FRAME_ROM(fp, 0x20);
    CV(0x800095ACu, "ii", "__osContGetInitData", 2, A(fp + 0x1F), A(status));
}
/* osContStartReadData 0x800097D0 (mq) */
s32 bl_cont_start_read(u32 mq)
{
    PP_FRAME_ROM(fp, 0x20);
    CV(0x8000E5B0u, "", "__osSiGetAccess", 0);
    if (pp_ld_u8(LASTCMD) != 1) {
        CV(0x800098E0u, "", "__osPackReadData", 0);
        CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(1), A(PIFRAM));
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(mq), A(0), A(1));
    }
    pp_st_s32(fp + 0x1C, (s32)CI(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, A(0), A(PIFRAM)));
    pp_st_u8(LASTCMD, 1);
    CV(0x8000E5F4u, "", "__osSiRelAccess", 0);
    return pp_ld_s32(fp + 0x1C);
}
/* osContGetReadData 0x80009854 (OSContPad *pad): {u16 button; s8 x, y; u8 errno} */
void bl_cont_get_read(u32 pad)
{
    u32 p = PIFRAM;
    for (s32 i = 0; i < pp_ld_u8(MAXCONT); i++, p += 8, pad += 6) {
        u8 err = (u8)((pp_ld_u8(p + 2) & 0xC0) >> 4);
        pp_st_u8(pad + 4, err);
        if (err == 0) {
            pp_st_u16(pad, pp_ld_u16(p + 4));
            pp_st_s8(pad + 2, pp_ld_s8(p + 6));
            pp_st_s8(pad + 3, pp_ld_s8(p + 7));
        }
    }
}

/* ---- timers ---------------------------------------------------------------- */
/* __osSetTimerIntr 0x8000C294 (u64 value) */
void bl_set_timer_intr(u64 v)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x1C, CI(0x8000C4B0u, "", "__osDisableInt", 0));
    pp_st_u32(TIMERCNT, CI(0x8000C970u, "", "osGetCount", 0));
    u64 c = pp_ld_u32(TIMERCNT) + v;
    pp_st_u64(fp + 0x20, c);
    CV(0x8000FB90u, "i", "__osSetCompare", 1, A((u32)c));
    CV(0x8000C520u, "i", "__osRestoreInt", 1, A(pp_ld_u32(fp + 0x1C)));
}

/* __osInsertTimer 0x8000C308 (t) -> the timer's value relative to its predecessor */
u64 bl_insert_timer(u32 t)
{
    PP_FRAME_ROM(fp, 0x38);
    pp_st_u32(fp + 0x24, CI(0x8000C4B0u, "", "__osDisableInt", 0));
    u32 head = pp_ld_u32(TIMERLIST);
    u32 it = pp_ld_u32(head);
    u64 tim = pp_ld_u64(t + 0x10);
    while (it != pp_ld_u32(TIMERLIST) && tim > pp_ld_u64(it + 0x10)) {
        tim -= pp_ld_u64(it + 0x10);
        it = pp_ld_u32(it);
    }
    pp_st_u32(fp + 0x34, it);
    pp_st_u64(fp + 0x28, tim);
    pp_st_u64(t + 0x10, tim);
    if (it != pp_ld_u32(TIMERLIST)) pp_st_u64(it + 0x10, pp_ld_u64(it + 0x10) - tim);
    pp_st_u32(t, it);
    pp_st_u32(t + 4, pp_ld_u32(it + 4));
    pp_st_u32(pp_ld_u32(it + 4), t);
    pp_st_u32(it + 4, t);
    CV(0x8000C520u, "i", "__osRestoreInt", 1, A(pp_ld_u32(fp + 0x24)));
    return tim;
}

/* osSetTimer 0x8000E3D0 (t, u64 countdown, u64 interval, mq, msg) */
s32 bl_set_timer(u32 t, u64 countdown, u64 interval, u32 mq, u32 msg)
{
    PP_FRAME_ROM(fp, 0x20);
    pp_st_u32(t, 0);
    pp_st_u32(t + 4, 0);
    pp_st_u64(t + 8, interval);
    if (countdown != 0) pp_st_u64(t + 0x10, countdown);
    else pp_st_u64(t + 0x10, interval);
    pp_st_u32(t + 0x18, mq);
    pp_st_u32(t + 0x1C, msg);
    u64 v = pp_call_l(0x8000C308u, "i", "__osInsertTimer", 1, A(t));
    pp_st_u64(fp + 0x18, v);
    if (pp_ld_u32(pp_ld_u32(TIMERLIST)) == t)
        CV(0x8000C294u, "ii", "__osSetTimerIntr", 2, A((u32)(v >> 32)), A((u32)v));
    return 0;
}

/* __osTimerInterrupt 0x8000C11C (viMgrMain, COUNTER message) */
void bl_timer_interrupt(void)
{
    PP_FRAME_ROM(fp, 0x28);
    u32 head = pp_ld_u32(TIMERLIST);
    if (pp_ld_u32(head) == head) return;
    for (;;) {
        u32 t = pp_ld_u32(pp_ld_u32(TIMERLIST));
        pp_st_u32(fp + 0x24, t);
        if (t == pp_ld_u32(TIMERLIST)) {
            CV(0x8000FB90u, "i", "__osSetCompare", 1, A(0));
            pp_st_u32(TIMERCNT, 0);
            return;
        }
        u32 count = CI(0x8000C970u, "", "osGetCount", 0);
        pp_st_u32(fp + 0x20, count);
        u32 elapsed = count - pp_ld_u32(TIMERCNT);
        pp_st_u32(fp + 0x1C, elapsed);
        pp_st_u32(TIMERCNT, count);
        if (elapsed < pp_ld_u64(t + 0x10)) {
            pp_st_u64(t + 0x10, pp_ld_u64(t + 0x10) - elapsed);
            u64 v = pp_ld_u64(t + 0x10);
            CV(0x8000C294u, "ii", "__osSetTimerIntr", 2, A((u32)(v >> 32)), A((u32)v));
            return;
        }
        pp_st_u32(pp_ld_u32(t + 4), pp_ld_u32(t));
        pp_st_u32(pp_ld_u32(t) + 4, pp_ld_u32(t + 4));
        pp_st_u32(t, 0);
        pp_st_u32(t + 4, 0);
        if (pp_ld_u32(t + 0x18) != 0)
            CI(0x800075E0u, "iii", "osSendMesg", 3, A(pp_ld_u32(t + 0x18)), A(pp_ld_u32(t + 0x1C)), A(0));
        if (pp_ld_u64(t + 8) != 0) {
            pp_st_u64(t + 0x10, pp_ld_u64(t + 8));
            pp_call_l(0x8000C308u, "i", "__osInsertTimer", 1, A(t));
        }
    }
}

/* ---- adapters --------------------------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define I(k) (a[k].v.i)
#define U64(k) ((u64)I(k) << 32 | I((k) + 1))
static PPRet t_si_create(const PPArg *a) { RET0; (void)a; bl_si_create_access(); return r; }
static PPRet t_si_get(const PPArg *a)    { RET0; (void)a; bl_si_get_access(); return r; }
static PPRet t_si_rel(const PPArg *a)    { RET0; (void)a; bl_si_rel_access(); return r; }
static PPRet t_pack_req(const PPArg *a)  { RET0; bl_pack_request(I(0) & 0xFF); return r; }
static PPRet t_pack_read(const PPArg *a) { RET0; (void)a; bl_pack_read(); return r; }
static PPRet t_get_init(const PPArg *a)  { RET0; bl_cont_get_init(I(0), I(1)); return r; }
static PPRet t_cont_init(const PPArg *a) { RET0; r.i = (u32)bl_cont_init(I(0), I(1), I(2)); return r; }
static PPRet t_start_q(const PPArg *a)   { RET0; r.i = (u32)bl_cont_start_query(I(0)); return r; }
static PPRet t_get_q(const PPArg *a)     { RET0; bl_cont_get_query(I(0)); return r; }
static PPRet t_start_rd(const PPArg *a)  { RET0; r.i = (u32)bl_cont_start_read(I(0)); return r; }
static PPRet t_get_rd(const PPArg *a)    { RET0; bl_cont_get_read(I(0)); return r; }
static PPRet t_set_intr(const PPArg *a)  { RET0; bl_set_timer_intr(U64(0)); return r; }
static PPRet t_insert(const PPArg *a)    { RET0; u64 v = bl_insert_timer(I(0)); r.i = (u32)(v >> 32); r.i2 = (u32)v; return r; }
/* o32: t in a0, countdown in a2/a3 (a1 pad), interval at sp+0x10, mq sp+0x18, msg sp+0x1C;
 * PPArg list as the callers pass it: t, pad, cd_hi, cd_lo, iv_hi, iv_lo, mq, msg */
static PPRet t_set_timer(const PPArg *a) { RET0; r.i = (u32)bl_set_timer(I(0), U64(2), U64(4), I(6), I(7)); return r; }
static PPRet t_timer_int(const PPArg *a) { RET0; (void)a; bl_timer_interrupt(); return r; }

#define E(nm, ad, sg, rt, fn) static const PPPortInfo bl_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(__osSiCreateAccessQueue, 0x8000E560u, "",         'v', t_si_create)
E(__osSiGetAccess,         0x8000E5B0u, "",         'v', t_si_get)
E(__osSiRelAccess,         0x8000E5F4u, "",         'v', t_si_rel)
E(__osPackRequestData,     0x80009658u, "i",        'v', t_pack_req)
E(__osPackReadData,        0x800098E0u, "",         'v', t_pack_read)
E(__osContGetInitData,     0x800095ACu, "ii",       'v', t_get_init)
E(osContInit,              0x80009450u, "iii",      'i', t_cont_init)
E(osContStartQuery,        0x80009730u, "i",        'i', t_start_q)
E(osContGetQuery,          0x800097ACu, "i",        'v', t_get_q)
E(osContStartReadData,     0x800097D0u, "i",        'i', t_start_rd)
E(osContGetReadData,       0x80009854u, "i",        'v', t_get_rd)
E(__osSetTimerIntr,        0x8000C294u, "ii",       'v', t_set_intr)
E(__osInsertTimer,         0x8000C308u, "i",        'l', t_insert)
E(osSetTimer,              0x8000E3D0u, "iiiiiiii", 'i', t_set_timer)
E(__osTimerInterrupt,      0x8000C11Cu, "",         'v', t_timer_int)
#undef E

const PPPortInfo *const boot_libultra_entries[] = {
    &bl___osSiCreateAccessQueue, &bl___osSiGetAccess, &bl___osSiRelAccess, &bl___osPackRequestData,
    &bl___osPackReadData, &bl___osContGetInitData, &bl_osContInit, &bl_osContStartQuery, &bl_osContGetQuery,
    &bl_osContStartReadData, &bl_osContGetReadData, &bl___osSetTimerIntr, &bl___osInsertTimer, &bl_osSetTimer,
    &bl___osTimerInterrupt, NULL
};
